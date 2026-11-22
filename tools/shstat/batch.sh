#!/bin/bash
# batch.sh DIR [spec args...]: shstat for every fragment shader in DIR, one line each:
# file instructions static_cycles max_warps
D=$1; shift
for f in $D/spv_*.spv; do
  spirv-dis "$f" 2>/dev/null | grep -q "OpEntryPoint Fragment" || continue
  ids=$(spirv-dis "$f" 2>/dev/null | grep -o "SpecId [0-9]*" | awk '{printf "%s=0 ", $2}')
  line=$(./run-nvk.sh ./shstat vs.spv "$f" $ids 2>&1 | tail -1)
  i=$(echo "$line" | grep -o "Instruction count: [0-9]*" | grep -o "[0-9]*$")
  c=$(echo "$line" | grep -o "Static cycle count: [0-9]*" | grep -o "[0-9]*$")
  w=$(echo "$line" | grep -o "Max warps/SM: [0-9]*" | grep -o "[0-9]*$")
  echo "$(basename $f) ${i:-ERR} ${c:-ERR} ${w:-ERR}"
done
