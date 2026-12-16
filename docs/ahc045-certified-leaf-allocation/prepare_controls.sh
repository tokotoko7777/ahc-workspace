#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
build() {
 local source=$1 id=$2 mode=$3
 local flags=()
 if [[ $mode != 'release' ]];then flags+=(-DAHC045_LATE_AUDIT "-DSB_LATE=$mode");fi
 taskset -c 8 g++ -std=gnu++23 "${flags[@]}" "$source" -o "$id"
}
if [[ ${1:-} == potentials ]];then
 for name in redirect_more terminal_more;do
  for z in "1 audit" "2 shadow" "3 greedy" "release plain";do
   read m k <<<"$z"
   build "src/potential_${name}.cpp" "bin/potential_${name}_$k" "$m" &
  done
 done
 wait
else
 sha256sum -c checkpoints/TERMINAL.sha256
 build src/frozen.cpp bin/frozen 1 &
 build src/frozen.cpp bin/frozen_shadow 2 &
 build src/frozen.cpp bin/frozen_greedy 3 &
 build src/frozen.cpp bin/frozen_release release &
 wait
fi
