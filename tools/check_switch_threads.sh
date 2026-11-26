#!/bin/bash
# check_switch_threads.sh <tbrb ELF>: fails if the Switch build detaches a thread anywhere.
#
# libnx leaves newlib's thread-detach hook out, so on the Switch pthread_detach answers ENOSYS and
# std::thread::detach throws std::system_error, which ends the game. 1.0.0's first build did that
# at the start (a black screen): its updater detached its thread. The PC build doesn't show it
# unless run with TBRB_TEST_SWITCH_LIMITS=1, so the release checks the console binary itself: no
# code may call std::thread::detach, and pthread_detach may only be reached from inside it (the
# C++ library's own copy, which nothing calls then).
set -euo pipefail
ELF=${1:?usage: check_switch_threads.sh <tbrb ELF>}
OBJDUMP=${OBJDUMP:-/opt/devkitpro/devkitA64/bin/aarch64-none-elf-objdump}
calls=$("$OBJDUMP" -d --no-show-raw-insn "$ELF" |
  grep -E '^[0-9a-f]+ <.*>:$|[[:space:]]bl?[[:space:]].*<(_ZNSt6thread6detachEv|pthread_detach)>' |
  awk '/^[0-9a-f]+ </ { fn = $2; next } { print fn " -> " $NF }')
bad=$(printf '%s\n' "$calls" | grep -v '^<_ZNSt6thread6detachEv>: -> <pthread_detach>$' | grep -v '^$' || true)
if [ -n "$bad" ]; then
  echo "check_switch_threads: thread detach calls in $ELF (libnx has no pthread_detach):" >&2
  printf '%s\n' "$bad" >&2
  exit 1
fi
echo "check_switch_threads: no thread detach in $(basename "$ELF")"
