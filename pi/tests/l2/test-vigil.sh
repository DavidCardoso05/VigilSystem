#!/usr/bin/env bash
# L2 test of the whole program: runs the simulation build of vigil against a real broker and
# plays the app with mosquitto_pub/sub. Start-up, remote commands, PIN change, clean stop,
# restored state, crash, corrupt database and start without MQTT.
#
#   cloud/mosquitto/run.sh                                  # in another terminal
#   pi/tests/l2/test-vigil.sh secrets/local.env [vigil]     # default: pi/build/vigil
#
# Uses home1 and a temporary database. Takes about 25 s. Do not run it while a real Pi of home1
# is connected to the same broker: both would use the same MQTT client id.
set -uo pipefail
cd "$(dirname "$0")/../../.."

ENV_FILE="${1:-}"; VIGIL="${2:-pi/build/vigil}"
[[ -f $ENV_FILE && -x $VIGIL ]] || { echo "Usage: $0 <env file> [vigil binary]"; exit 2; }
# shellcheck disable=SC1090
source "$ENV_FILE"
D="$(mktemp -d)"; VPID=""; SPID=""
cleanup() { [[ -n $VPID ]] && kill -9 "$VPID" 2>/dev/null; [[ -n $SPID ]] && kill "$SPID" 2>/dev/null; rm -rf "$D"; }
trap cleanup EXIT
PASS=0; FAIL=0
ok()  { echo "  ✅ $1"; PASS=$((PASS+1)); }
bad() { echo "  ❌ $1"; FAIL=$((FAIL+1)); }

abs() { [[ $1 = /* ]] && echo "$1" || echo "$PWD/$1"; }
cat > "$D/broker.conf" <<C
[broker]
host = $HOST
port = $PORT
ca_file = $(abs "$CAFILE")
secret_file = $(abs "$DEVICE_PASS_FILE")
C
printf '[home]\nhome_id = home1\n[paths]\ndatabase = %s/data/vigil.db\n' "$D" > "$D/vigil.conf"
NEW_PIN=480913   # a test value; long enough not to appear in the log by chance

T=vigil/home1
app=(-V mqttv5 -h "$HOST" -p "$PORT" --cafile "$CAFILE" -u "$APP_USER" -P "$(cat "$APP_PASS_FILE")")
dev=(-V mqttv5 -h "$HOST" -p "$PORT" --cafile "$CAFILE" -u "$DEVICE_USER" -P "$(cat "$DEVICE_PASS_FILE")")
: > "$D/app"
mosquitto_sub "${app[@]}" -i vigil-test-app-sub -q 1 -v -t $T/status -t $T/alert -t $T/event \
  -t $T/response -t $T/connection > "$D/app" 2>"$D/app.err" & SPID=$!
sleep 1

MARK=0
mark()   { MARK=$(wc -l < "$D/app"); }                     # look only at what comes after this
since()  { tail -n +$((MARK+1)) "$D/app"; }
expect() { # expect <description> <seconds> <regex>
  local end=$((SECONDS+$2))
  while (( SECONDS <= end )); do since | grep -qE "$3" && { ok "$1"; return 0; }; sleep 0.1; done
  bad "$1"; return 1; }
start()  { "$VIGIL" -c "${1:-$D/broker.conf}" -C "$D/vigil.conf" 2>>"$D/log" & VPID=$!; }
stop()   { # SIGTERM; checks the exit code and that it ends in time
  local t0=$SECONDS; kill -TERM "$VPID"
  for _ in $(seq 100); do kill -0 "$VPID" 2>/dev/null || break; sleep 0.1; done
  if kill -0 "$VPID" 2>/dev/null; then bad "$1: still running after 10 s"; kill -9 "$VPID"; fi
  wait "$VPID"; local rc=$?; VPID=""
  [[ $rc -eq 0 ]] && ok "$1: exit code 0 in $((SECONDS-t0)) s" || bad "$1: exit code $rc"; }
N=0
cmd()    { N=$((N+1)); mark   # cmd <type> [more JSON fields]
  mosquitto_pub "${app[@]}" -i vigil-test-app-pub -q 1 -t $T/cmd -D publish message-expiry-interval 30 \
    -m "{\"request_id\":\"t$N\",\"type\":\"$1\"${2:-}}"; }

echo "1. First start"
start
expect "online" 5 "connection .*\"online\""
expect "status DISARMED" 3 "status .*\"armed_state\":\"DISARMED\""

echo "2. Remote commands"
cmd arm
expect "arm: OK" 3 "response .*\"t$N\".*\"OK\""
expect "arm: status ARMED" 3 "status .*\"ARMED\""
expect "arm: event stored and sent" 3 "event .*\"ARMED\".*\"REMOTE\""
cmd disarm ',"pin":"999999"'
expect "disarm with a wrong PIN: INVALID_PIN" 3 "response .*\"t$N\".*\"INVALID_PIN\""
cmd disarm ',"pin":"1234"'
expect "disarm with the default PIN: OK" 3 "response .*\"t$N\".*\"OK\""
expect "disarm: status DISARMED" 3 "status .*\"DISARMED\""
cmd change_pin ",\"pin\":\"1234\",\"new_pin\":\"$NEW_PIN\""
expect "change_pin: OK" 3 "response .*\"t$N\".*\"OK\""
cmd arm
expect "armed again" 3 "event .*\"ARMED\""

echo "3. Clean stop (AT-15)"
mark; stop "SIGTERM"
expect "offline published at once" 1 "connection .*\"offline\""

echo "4. Restart: state and PIN restored (AT-17)"
mark; start
expect "status ARMED" 5 "status .*\"armed_state\":\"ARMED\""
cmd disarm ',"pin":"1234"'
expect "the old PIN is refused" 3 "response .*\"t$N\".*\"INVALID_PIN\""
cmd disarm ",\"pin\":\"$NEW_PIN\""
expect "the new PIN works" 3 "response .*\"t$N\".*\"OK\""

echo "5. Crash (kill -9) and restart"
expect "disarm stored before the crash" 3 "event .*\"DISARMED\""
mark; kill -9 "$VPID"; wait "$VPID" 2>/dev/null; VPID=""
expect "Last Will: offline" 5 "connection .*\"offline\""
mark; start
expect "status DISARMED" 5 "status .*\"armed_state\":\"DISARMED\""
stop "SIGTERM"

echo "6. Corrupt database (AT-20)"
rm -f "$D"/data/vigil.db-*; head -c 8192 /dev/zero | tr '\0' x > "$D/data/vigil.db"
mark; start
expect "alert FAULT DATABASE" 5 "alert .*\"FAULT\".*\"DATABASE\""
expect "status DISARMED" 3 "status .*\"armed_state\":\"DISARMED\""
ls "$D"/data/vigil.db.corrupt-* >/dev/null 2>&1 && ok "the corrupt file is kept" || bad "the corrupt file is gone"
stop "SIGTERM"

echo "7. Without MQTT"
start "$D/no-such-file"; sleep 2
kill -0 "$VPID" 2>/dev/null && ok "keeps running without broker.conf" || bad "ended without broker.conf"
stop "SIGTERM"

echo "8. Log"
grep -q "mqtt: not configured" "$D/log" && ok "the missing configuration is logged" || bad "not logged"
grep -qE "health:|failed:" "$D/log" && bad "a thread was late or failed" || ok "no thread was late or failed"
if grep -qF -e "$NEW_PIN" -e "$(cat "$DEVICE_PASS_FILE")" "$D/log"; then bad "a PIN or the password is in the log"
else ok "no PIN and no password in the log"; fi

for t in status connection; do   # leave no retained test messages
  mosquitto_pub "${dev[@]}" -i vigil-test-dev-clean -q 1 -r -n -t $T/$t 2>/dev/null
done
echo; echo "Result: $PASS passed, $FAIL failed"
[[ $FAIL -eq 0 ]] || { echo "--- vigil log"; tail -60 "$D/log"; echo "--- app"; tail -20 "$D/app"; cat "$D/app.err"; }
[[ $FAIL -eq 0 ]]
