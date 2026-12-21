# EMQX Serverless authorization rules (VigilSystem)

Enter these rules in **Access Control → Authorization**. They match `cloud/mosquitto/acl`.

EMQX checks username and client-ID rules first, then "All users" rules, and applies the first match.
Serverless **allows** anything that no rule matches, so the deny-all rule is mandatory and always last.

Each home has two users (DEC-015): `vigil-device-<home_id>` (the Pi) and `vigil-app-<home_id>` (every phone of that home), with **12 rules per home**, all under `vigil/<home_id>/`. The implemented home is `home1`, so the deployment has **13 rules**: the 12 below plus deny-all.

| # | Type | Username | Topic | Action | Permission | Why |
|---|------|----------|-------|--------|------------|-----|
| 1 | Username | `vigil-device-home1` | `vigil/home1/status` | Publish | Allow | Retained system state |
| 2 | Username | `vigil-device-home1` | `vigil/home1/alert` | Publish | Allow | Intrusion, fire, power and fault alerts |
| 3 | Username | `vigil-device-home1` | `vigil/home1/event` | Publish | Allow | Log events |
| 4 | Username | `vigil-device-home1` | `vigil/home1/response` | Publish | Allow | Replies to commands |
| 5 | Username | `vigil-device-home1` | `vigil/home1/connection` | Publish | Allow | "online" + Last Will "offline" |
| 6 | Username | `vigil-device-home1` | `vigil/home1/cmd` | Subscribe | Allow | Receive commands |
| 7 | Username | `vigil-app-home1` | `vigil/home1/cmd` | Publish | Allow | Send commands |
| 8 | Username | `vigil-app-home1` | `vigil/home1/status` | Subscribe | Allow | Status card |
| 9 | Username | `vigil-app-home1` | `vigil/home1/alert` | Subscribe | Allow | Alert notifications |
| 10 | Username | `vigil-app-home1` | `vigil/home1/event` | Subscribe | Allow | Recent events list |
| 11 | Username | `vigil-app-home1` | `vigil/home1/response` | Subscribe | Allow | Command results |
| 12 | Username | `vigil-app-home1` | `vigil/home1/connection` | Subscribe | Allow | Device online/offline |
| 13 | AllUsers | — | `#` | Publish & Subscribe | **Deny** | Block everything else |

**Another home** (`<home_id>` = `home2`, …): add its two users and repeat rules 1–12 with `home1` replaced by the new `home_id`, **before** the deny-all rule. No code changes. The user and rule limits of EMQX Serverless are not verified yet (Master Context N-13).

Placeholders such as `${username}` are not used: a placeholder must replace a whole topic segment, so it cannot serve both the device and the app role (DEC-015, 15.4).

What this guarantees (checked by `cloud/test-broker.sh`, sections 4 and 6):
- A leaked **app** password can only send commands to its own home. Disarming still needs the PIN, and the app can't fake alerts, status or "online", read other phones' commands (which carry PINs), or reach another home.
- A leaked **device** password needs physical access to the SD card. Even then it can't read alerts or status, or reach another home.
