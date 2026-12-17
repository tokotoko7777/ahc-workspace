#!/usr/bin/env bash
set -euo pipefail
g=(run/k4-dual-guard-v3-short run/k4-dual-guard-v3-edge run/k4-dual-guard-v3-kshort run/k4-dual-guard-v3-klong)
if [[ ${1:-} == prepare ]]; then
 sha256sum -c stage/k4-dual-v2-frozen.sha256 >/dev/null
 python3 stage/make_k4_guard_v3.py
 python3 stage/cases.py "${g[0]}" k4-dual-guard-v3-short --count 12 --K 4 --T 4000
 python3 stage/cases.py "${g[1]}" k4-dual-guard-v3-edge --count 12 --K 4 --T 12003
 for k in 5 7 13 20; do
  python3 stage/cases.py "run/k4-dual-guard-v3-k${k}-short" "k4-dual-guard-v3-k${k}-short" --count 3 --K "$k" --T 4000
  python3 stage/cases.py "run/k4-dual-guard-v3-k${k}-long" "k4-dual-guard-v3-k${k}-long" --count 3 --K "$k" --T 16000
 done
 python3 stage/assemble_k4_guard_v3_layers.py "${g[2]}" run/k4-dual-guard-v3-k{5,7,13,20}-short
 python3 stage/assemble_k4_guard_v3_layers.py "${g[3]}" run/k4-dual-guard-v3-k{5,7,13,20}-long
 python3 stage/plan_k4_guard_v3.py run/k4-guard-v3-prereg
 sha256sum stage/{K4_DUAL_GUARD_V3_PROTOCOL.md,make_k4_guard_v3.py,run_k4_guard_v3.py,k4_guard_v3_gate.py,run_k4_guard_v3.sh,plan_k4_guard_v3.py,assemble_k4_guard_v3_layers.py,audit_k4_guard_v3.py,replay.py,render_replay.py,cases.py,run_k4_dual_v2.py,k4_dual_v2_gate.py,k4-dual-v2-frozen.sha256}  run/{render_only.cpp,k4_dual.cpp} bin/{render_only,k4_dual} official/tools/target/release/{gen,vis}  run/k4-dual-hold48/{summary.json,scores.csv} run/k4-dual-v2-56/{scores.csv,summary.json,guard_diffs.csv} run/k4-guard-v3-prereg/{schedule.csv,plan.json,new_seeds.txt,excluded_prior_seeds.txt}  "${g[@]/%//meta.csv}" "${g[@]/%//seeds.txt}" "${g[0]}"/in/* "${g[1]}"/in/* "${g[2]}"/in/* "${g[3]}"/in/* >stage/k4-guard-v3-frozen.sha256
 exit
fi
sha256sum -c stage/k4-guard-v3-frozen.sha256
taskset -c 6 python3 -u stage/run_k4_guard_v3.py run/k4-guard-v3 "${g[@]}"
python3 stage/k4_guard_v3_gate.py run/k4-guard-v3 run/k4-dual-v2-56
