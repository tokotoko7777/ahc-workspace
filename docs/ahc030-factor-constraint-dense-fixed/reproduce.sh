#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $# -eq 2 ]] || { echo "usage: $0 /path/to/official/gen /path/to/official/tester" >&2; exit 2; }
GEN=$(realpath "$1"); TESTER=$(realpath "$2")
mkdir -p run bin
cp formal_baseline.cpp run/formal_baseline.cpp
for name in factor-natural factor-high12 factor-high18 shape-small2 shape-small3; do
 dir="run/$name"
 mkdir -p "$dir"
 extra=()
 case "$name" in factor-high12) extra=(--N 20 --M 12);; factor-high18) extra=(--N 20 --M 18);;
 shape-small2) extra=(--N 10 --M 2);; shape-small3) extra=(--N 10 --M 3);; esac
 "$GEN" "evidence/input/$name/seeds.txt" -d "$dir/in" -v "${extra[@]}" >"$dir/gen.csv"
 cmp "$dir/gen.csv" "evidence/input/$name/gen.csv"
 cp "evidence/input/$name/meta.csv" "$dir/"
done
for unit in old_tape audit audit_poly audit_dense test_dense ref_dump policy_dump; do
 case $unit in old_tape) exe=old-tape;; audit_poly) exe=audit-poly;; audit_dense) exe=audit-dense;;
 test_dense) exe=test-dense;; ref_dump) exe=ref-dump;; policy_dump) exe=policy-dump;; *) exe="$unit";; esac
 "${CXX:-g++}" -std=c++23 -Wno-subobject-linkage -I run "stage/$unit.cpp" -o "bin/$exe"
done
bin/test-dense
for name in factor-natural factor-high12 factor-high18; do
 python3 stage/tapes.py "run/$name" "run/tape-$name" --tester "$TESTER"
done
for name in shape-small2 shape-small3; do
 python3 stage/tapes.py "run/$name" "run/tape-$name" --tester "$TESTER" --modes 0
done
s=(run/tape-factor-natural run/tape-factor-high12 run/tape-factor-high18)
python3 stage/measure.py run/factor-audit.tsv "${s[@]}" --bound 50000 --cap 512 --work 300000
python3 stage/measure_poly.py run/constraint-audit.tsv "${s[@]}" --bound 50000 --cap 512 --work 300000
python3 stage/measure_dense.py run/dense-audit.tsv "${s[@]}" --bound 50000 --cap 4096 --work 650000
python3 stage/independent_dense.py run/dense-audit.tsv run run/independent-rescues.tsv
python3 stage/policy_audit.py run/dense-audit.tsv run/policy-control.tsv
python3 stage/query_value.py run/dense-audit.tsv run run/query-value.tsv
python3 stage/query_details.py run/query-value.tsv run/query-details
python3 stage/small_support.py run/small-support run/tape-shape-small2 run/tape-shape-small3
python3 stage/fixed_verify.py . run
