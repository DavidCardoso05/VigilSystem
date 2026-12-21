#!/usr/bin/env bash
# Builds, for the laptop, the same Paho MQTT versions the Pi image uses (Buildroot 2026.08:
# paho-mqtt-c 1.3.16, paho-mqtt-cpp 1.3.2) and installs them in a private prefix, so the
# simulation build and the L2 tests run exactly the MQTT library code that runs on the Pi.
# The distribution's Paho (1.2.0 on Ubuntu 24.04) silently drops MQTT 5 fields that the Pi
# code relies on (DISCONNECT reason 0x04, CONNACK reason codes).
#
#   pi/tools/build-paho-host.sh                 # installs into ~/.local/paho-1.3
#   PREFIX=/some/dir pi/tools/build-paho-host.sh
#
# Then configure the laptop build with -DCMAKE_PREFIX_PATH=$HOME/.local/paho-1.3.
# Uses the source tarballs Buildroot already downloaded (and checked against its hashes).
# No sudo: nothing is installed outside PREFIX.
set -euo pipefail

PREFIX="${PREFIX:-$HOME/.local/paho-1.3}"
BR_DL="${BR_DL:-$HOME/buildroot/buildroot-2026.08/dl}"
C_VERSION=1.3.16
CPP_VERSION=1.3.2
C_TAR="$BR_DL/paho-mqtt-c/paho-mqtt-c-$C_VERSION.tar.gz"
CPP_TAR="$BR_DL/paho-mqtt-cpp/paho-mqtt-cpp-$CPP_VERSION.tar.gz"

for t in "$C_TAR" "$CPP_TAR"; do
  if [[ ! -f $t ]]; then
    echo "Missing $t"
    echo "Download it with Buildroot: make paho-mqtt-c-source paho-mqtt-cpp-source"
    echo "(or set BR_DL to the folder that holds paho-mqtt-c/ and paho-mqtt-cpp/)"
    exit 1
  fi
done

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
JOBS="$(nproc)"

echo "== Paho C $C_VERSION -> $PREFIX"
mkdir -p "$WORK/c" && tar -xzf "$C_TAR" -C "$WORK/c" --strip-components=1
cmake -S "$WORK/c" -B "$WORK/c/build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" \
  -DPAHO_WITH_SSL=TRUE -DPAHO_HIGH_PERFORMANCE=TRUE \
  -DPAHO_BUILD_SHARED=TRUE -DPAHO_BUILD_STATIC=FALSE \
  -DPAHO_ENABLE_TESTING=FALSE -DPAHO_ENABLE_CPACK=FALSE > /dev/null
cmake --build "$WORK/c/build" -j "$JOBS" > /dev/null
cmake --install "$WORK/c/build" > /dev/null

echo "== Paho C++ $CPP_VERSION -> $PREFIX"
mkdir -p "$WORK/cpp" && tar -xzf "$CPP_TAR" -C "$WORK/cpp" --strip-components=1
cmake -S "$WORK/cpp" -B "$WORK/cpp/build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" \
  -DCMAKE_PREFIX_PATH="$PREFIX" \
  -DPAHO_WITH_SSL=TRUE -DPAHO_BUILD_SHARED=TRUE -DPAHO_BUILD_STATIC=FALSE > /dev/null
cmake --build "$WORK/cpp/build" -j "$JOBS" > /dev/null
cmake --install "$WORK/cpp/build" > /dev/null

echo
echo "Done. Configure the laptop build with:"
echo "  cmake -S pi -B pi/build -G Ninja -DVIGIL_SIM=ON -DVIGIL_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH=$PREFIX"
