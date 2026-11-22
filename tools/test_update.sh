#!/usr/bin/env bash
# test_update.sh <default.xex> <tbrb.nro>: the in-game update's own parts (src/tbrb_update_core.cpp) tested on a
# computer. Builds tools/test_update.cpp with OpenSSL, locks the .nro with tools/lock_nro.py, serves it with
# tools/test_update_server.py and installs it from there as the port does.
set -euo pipefail
R=$(cd "$(dirname "$0")/.." && pwd)
XEX=${1:?usage: test_update.sh <default.xex> <tbrb.nro>}
NRO=${2:?usage: test_update.sh <default.xex> <tbrb.nro>}
T=$(mktemp -d)
trap 'kill $SERVER 2>/dev/null || true; rm -rf "$T"' EXIT
g++ -std=c++20 -O2 -Wall -I"$R" "$R/tools/test_update.cpp" "$R/src/tbrb_update_core.cpp" -lcrypto -lz -o "$T/test_update"
python3 "$R/tools/lock_nro.py" lock "$NRO" "$XEX" "$T/nro.locked" > /dev/null
PORT=$((20000 + RANDOM % 20000))
python3 "$R/tools/test_update_server.py" "$T/nro.locked" "$PORT" &
SERVER=$!
for _ in $(seq 50); do (exec 3<>/dev/tcp/127.0.0.1/$PORT) 2> /dev/null && break; sleep 0.1; done
"$T/test_update" "$PORT" "$T/nro.locked" "$XEX" "$NRO" "$T"
