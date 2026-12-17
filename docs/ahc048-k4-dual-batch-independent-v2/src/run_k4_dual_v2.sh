#!/usr/bin/env bash
set -euo pipefail
g=(run/k4-dual-v2-nat run/k4-dual-v2-boundary run/k4-dual-v2-expensive run/k4-dual-v2-short run/k4-dual-v2-edge run/k4-dual-v2-kshort run/k4-dual-v2-klong)
if [[ ${1:-} == prepare ]]; then
 sha256sum -c stage/k4-dual-frozen.sha256 >/dev/null
 python3 stage/cases.py run/k4-dual-v2-nat-pool k4-dual-v2-nat-pool --count 128 --K 4
 python3 stage/select_k4_dual_independent.py run/k4-dual-v2-nat-pool "${g[0]}"
 python3 stage/cases.py "${g[1]}" k4-dual-v2-boundary --count 8 --K 4 --T 12004
 python3 stage/cases.py "${g[2]}" k4-dual-v2-expensive --count 8 --K 4 --T 12004 --D 10000
 python3 stage/cases.py "${g[3]}" k4-dual-v2-short --count 4 --K 4 --T 4000
 python3 stage/cases.py "${g[4]}" k4-dual-v2-edge --count 4 --K 4 --T 12003
 for k in 5 7 13 20; do
  python3 stage/cases.py "run/k4-dual-v2-k${k}-short" "k4-dual-v2-k${k}-short" --count 1 --K "$k" --T 4000
  python3 stage/cases.py "run/k4-dual-v2-k${k}-long" "k4-dual-v2-k${k}-long" --count 1 --K "$k" --T 16000
 done
 python3 stage/assemble_k4_guard_layers.py "${g[5]}" run/k4-dual-v2-k{5,7,13,20}-short
 python3 stage/assemble_k4_guard_layers.py "${g[6]}" run/k4-dual-v2-k{5,7,13,20}-long
 sha256sum stage/{K4_DUAL_V2_PROTOCOL.md,run_k4_dual_v2.sh,run_k4_dual_v2.py,k4_dual_v2_gate.py,cases.py,assemble_k4_guard_layers.py,select_k4_dual_independent.py,replay.py,render_replay.py,k4-dual-frozen.sha256,k4-dual-independent-frozen.sha256} run/{render_only.cpp,k4_dual.cpp} bin/{render_only,k4_dual} official/tools/target/release/{gen,vis} run/k4-dual-v2-nat-pool/{meta.csv,seeds.txt} "${g[@]/%//meta.csv}" run/k4-dual-hold48/summary.json >stage/k4-dual-v2-frozen.sha256
 exit
fi
sha256sum -c stage/k4-dual-v2-frozen.sha256
taskset -c 6 python3 -u stage/run_k4_dual_v2.py run/k4-dual-v2-56 "${g[@]}"
python3 stage/k4_dual_v2_gate.py run/k4-dual-v2-56
