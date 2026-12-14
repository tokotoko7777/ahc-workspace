#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
base="$(realpath "${1:?public frozen AHC003 main.cpp}")"
gen="$(realpath "${2:?official gen binary}")"
tester="$(realpath "${3:?official tester binary}")"
out="$(realpath -m "${4:?new output directory}")"
pin=()
if [[ -n "${5-}" ]]; then pin=(taskset -c "$5"); fi
[[ ! -e "$out/scores.csv" ]] || { echo "choose new output folder" >&2; exit 1; }
mkdir -p "$out/bin" "$out/dev" "$out/holdout"
export LC_ALL=C
python3 -B "$root/patch_solver.py" "$base" > "$out/solver.cpp"
g++ -std=c++23 -O3 -I "$root" "$out/solver.cpp" -o "$out/bin/incumbent"
g++ -std=c++23 -O3 -I "$root" -DAHC003_PROBE_ARM=0 "$out/solver.cpp" -o "$out/bin/audit"
g++ -std=c++23 -O3 -I "$root" -DAHC003_PROBE_ARM=1 "$out/solver.cpp" -o "$out/bin/fixed"
g++ -std=c++23 -O3 -I "$root" -DAHC003_PROBE_ARM=2 "$out/solver.cpp" -o "$out/bin/tempered"
g++ -std=c++23 -O3 -I "$root" "$root/probe_value_test.cpp" -o "$out/bin/test"
"${pin[@]}" "$out/bin/test" | tee "$out/unit-test.log"
for suite in dev holdout; do
    cp "$root/$suite-seeds.txt" "$out/$suite/seeds.txt"
    (cd "$out/$suite" && "${pin[@]}" "$gen" seeds.txt)
done
"${pin[@]}" python3 -B "$root/benchmark.py" "$out" "$tester" "$out/bin"
