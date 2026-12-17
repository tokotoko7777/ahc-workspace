#!/usr/bin/env bash
set -euo pipefail
python3 stage/cases.py run/tetra-tape-nat tetra-tape-nat --count 5 --K 4
python3 stage/cases.py run/tetra-tape-wide tetra-tape-wide --count 3 --K 4 --T 64000 --D 700
python3 stage/cases.py run/tetra-tape-short tetra-tape-short --count 3 --K 4 --T 4000 --D 1600
sha256sum stage/{TETRA_TAPE_PROTOCOL.md,tetra48_tape.cpp,tetra48_deadline.cpp,tetra48.hpp,batch_lane.hpp,run_tetra_tape.py,tetra_tape_gate.py} run/tetra-tape-*/meta.csv run/tetrafixed-public/meta.csv >stage/tetra-tape-frozen.sha256
sha256sum -c stage/tetra-tape-frozen.sha256
g++ -std=c++23 stage/tetra48_tape.cpp -o bin/tetra48_tape
g++ -std=c++23 stage/tetra48_deadline.cpp -o bin/tetra48_deadline
raw=(run/tetrafixed-public/in/*.txt)
{
 printf 'mode\tq\tcaps\trepeat_or_ms\tfixtures\tn\tcpu\twall\trss\tfingerprint\n'
 for q in 19 95; do
  for c in full caps; do
   for f in brute adaptive adaptive brute; do bin/tetra48_deadline "$f" "$q" "$c" -100 "${raw[@]}"; done
  done
 done
} >run/tetra-bench/cpu100-strict.tsv
python3 -u stage/run_tetra_tape.py run/tetra-tape11 run/tetra-tape-nat run/tetra-tape-wide run/tetra-tape-short
python3 stage/tetra_tape_gate.py run/tetra-tape11 >run/tetra-tape11/check_summary_stdout.json
