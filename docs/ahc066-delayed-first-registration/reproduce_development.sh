#!/usr/bin/env bash
set -euo pipefail
# bash reproduce_development.sh /path/to/official/tools ./dev-out [cpu]
base="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?official tools}")";mkdir -p "${2:?output dir}"
out="$(realpath "$2")"
pin=(); [[ -z "${3:-}" ]] || pin=(taskset -c "$3")
cd "$base"
cargo build --manifest-path "$tools/Cargo.toml" --locked --release --bin gen --bin vis
gen="$tools/target/release/gen";vis="$tools/target/release/vis"
patch -s -o "$out/phase.cpp" incumbent.cpp phase.patch
patch -s -o "$out/feedback.cpp" "$out/phase.cpp" feedback.patch
patch -s -o "$out/selective.cpp" "$out/feedback.cpp" selective.patch
g++ -std=gnu++23 fixed_portfolio.cpp -o "$out/fixed"
g++ -std=gnu++23 merge_seed_benchmark.cpp -o "$out/merge"
for p in 0 1 2; do g++ -std=gnu++23 -DAHC066_MS=270 -DAHC066_DELAY="$p" "$out/phase.cpp" -o "$out/phase$p"; done
for s in '0 0 4 immediate' '1 0 4 before' '2 0 4 after' '1 1 4 before-feedback' '0 1 4 immediate-feedback' \
    '0 0 6 immediate-mutations' '1 0 6 mut-before' '2 0 6 mut-after' '0 1 6 mut-immediate-feedback' '2 1 6 mut-after-feedback'; do
  read -r a b c d <<< "$s"
  g++ -std=gnu++23 -DAHC066_MS=840 -DAHC066_DELAY="$a" -DAHC066_FEEDBACK="$b" -DAHC066_ARM="$c" "$out/feedback.cpp" -o "$out/$d"
done
g++ -std=gnu++23 -DAHC066_MS=840 -DAHC066_DELAY=2 -DAHC066_ARM=6 -DAHC066_SELECTIVE=1 "$out/selective.cpp" -o "$out/selective"
python3 -B gen_cases.py "$gen" "$out/dev" 6653048001 28
python3 -B gen_cases.py "$gen" "$out/pilot" 6653077001 30
python3 -B gen_cases.py "$gen" "$out/finaldev" 6653114101 26
python3 -B gen_cases.py "$gen" "$out/third" 6653139201 19
"${pin[@]}" python3 -B measure.py "$vis" "$out/dev/in" "$out/dev/meta.csv" "$out/dev.csv" \
   "immediate=$out/phase0" "before=$out/phase1" "after=$out/phase2"
"${pin[@]}" python3 -B measure.py "$vis" "$out/pilot/in" "$out/pilot/meta.csv" "$out/pilot.csv" \
   "immediate=$out/immediate" "before=$out/before" "after=$out/after" \
   "before-feedback=$out/before-feedback" "immediate-feedback=$out/immediate-feedback" "immediate-mutations=$out/immediate-mutations"
"${pin[@]}" python3 -B measure.py "$vis" "$out/finaldev/in" "$out/finaldev/meta.csv" "$out/finaldev.csv" \
   "immediate=$out/immediate-mutations" "before=$out/mut-before" "after=$out/mut-after" \
   "immediate-feedback=$out/mut-immediate-feedback" "after-feedback=$out/mut-after-feedback"
"${pin[@]}" python3 -B measure.py "$vis" "$out/third/in" "$out/third/meta.csv" "$out/third.csv" \
   "immediate=$out/immediate-mutations" "before=$out/mut-before" "after=$out/mut-after" "selective=$out/selective"
printf 'case,word,immediate_keys,immediate_exp,before_keys,before_exp,after_keys,after_exp,site,pre_swaps\n' > "$out/fixed-portfolio.csv"
printf 'case,word_first_ball_pairs,distinct_after_registration,registration_states,original_ms,merged_ms,checksum\n' > "$out/merge-seed-benchmark.csv"
for p in "$out"/dev/in/*.txt; do
  name="$(basename "$p" .txt)"
  "${pin[@]}" "$out/fixed" < "$p" | sed "s/^/$name,/" >> "$out/fixed-portfolio.csv"
  "${pin[@]}" "$out/merge" < "$p" | sed "s/^/$name,/" >> "$out/merge-seed-benchmark.csv"
done

