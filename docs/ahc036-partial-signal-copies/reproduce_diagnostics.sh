#!/usr/bin/env bash
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")" && pwd)
work=$(realpath -m "${1:?reproduce_diagnostics.sh WORK ASSETS [CPU]}")
assets=$(realpath "${2:?See SOURCES.md}")
cpu=${3:-0}
mkdir -p "$work/fresh"
compile(){ local out=$1; shift; g++ -std=c++23 -DAHC036_STATS "$@" -o "$work/$out"; }
cd "$root"
base=route_feedback.cpp
compile long300 -DAHC036_BUDGET_MS=300 frozen_frontier.cpp
compile single300 -DAHC036_BUDGET_MS=300 -DAHC036_FEEDBACK=1 "$base"
compile pair300 -DAHC036_BUDGET_MS=300 -DAHC036_FEEDBACK=2 "$base"
compile bit300 -DAHC036_BUDGET_MS=300 -DAHC036_BIT_FRONTIER "$base"
compile bitpair300 -DAHC036_BUDGET_MS=300 -DAHC036_BIT_FRONTIER -DAHC036_FEEDBACK=2 -DAHC036_SEED_PCT=60 "$base"
compile bitsplice300 -DAHC036_BUDGET_MS=300 -DAHC036_BIT_FRONTIER -DAHC036_SPLICE=20 "$base"
compile bittrim300 -DAHC036_BUDGET_MS=300 -DAHC036_BIT_FRONTIER -DAHC036_TRIM=2 "$base"
compile splice300_rebuilt -DAHC036_BUDGET_MS=300 solver.cpp
compile motif300 -DAHC036_BUDGET_MS=300 motif_challenger.cpp
python3 make_fixed.py "$work/workcap.cpp"
compile workold -DAHC036_FIXED_LAYOUTS=10 "$work/workcap.cpp"
compile workbit -DAHC036_FIXED_LAYOUTS=10 -DAHC036_BIT_FRONTIER "$work/workcap.cpp"
python3 make_diagnostic.py "$work/diagnostic_fixed.cpp"
compile exact_fast -DAHC036_FEEDBACK=2 -DAHC036_FIXED=5 "$work/diagnostic_fixed.cpp"
compile exact_delta -DAHC036_FEEDBACK=2 -DAHC036_FIXED=5 -DAHC036_VERIFY_DELTA "$work/diagnostic_fixed.cpp"
bench(){ python3 bench.py "$@" --assets "$assets" --work "$work/fresh" --build "$work" --cores "$cpu"; }
bench generate fresh
bench run dev --key dev300 --arms long300 single300 pair300
bench run dev --key devbits --arms long300 bit300 bitpair300
bench run dev --key devsplice --arms bit300 bitsplice300
bench run dev --key devtrim --arms bit300 bittrim300
bench run dev --key devmotif --arms splice300_rebuilt motif300
bench run fixed --key fixed_caps --arms workold workbit --diagnostic
bench run fixed --key delta_fixed --arms exact_fast exact_delta --diagnostic
