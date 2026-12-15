#!/usr/bin/env bash
set -euo pipefail
# Reproduce frozen development versions and their paired case ledgers.
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(realpath "${1:?official tools}")"
mkdir -p "${2:?out dir}";out="$(realpath "$2")"
pin=(); [[ -z "${3:-}" ]] || pin=(taskset -c "$3")
cd "$here"
cargo build --manifest-path "$tools/Cargo.toml" --release --locked --bin gen --bin tester
gen="$tools/target/release/gen";tester="$tools/target/release/tester"
g++ -std=gnu++23 replay_fast.cpp -o "$out/replay"
patch -s -o "$out/v1.cpp" incumbent.cpp first-forecast.patch
patch -s -o "$out/v2.cpp" "$out/v1.cpp" spread-tile.patch
patch -s -o "$out/v3.cpp" "$out/v2.cpp" proactive.patch
patch -s -o "$out/v4.cpp" "$out/v3.cpp" stronger-time-control.patch
for x in '0 0 anchor' '0 2 strong' '1 2 now' '2 2 future' '0 3 wide' '2 3 joint'; do
 read -r a b c <<< "$x"
 g++ -std=gnu++23 -DAHC069_FORECAST="$a" -DAHC069_EXCHANGE="$b" "$out/v1.cpp" -o "$out/dev-$c"
done
for x in '0 2 15 strong' '1 2 15 now' '2 2 15 future' '0 3 15 wide' '2 3 15 joint' '3 3 15 tile' '0 2 23 strong23'; do
 read -r a b c d <<< "$x"
 g++ -std=gnu++23 -DAHC069_TIME=840 -DAHC069_FORECAST="$a" -DAHC069_EXCHANGE="$b" -DAHC069_SEARCH_OPTION="$c" "$out/v2.cpp" -o "$out/pilot-$d"
done
for x in '2 2 pfuture' '2 3 pjoint' '3 3 ptile'; do
 read -r a b c <<< "$x"
 g++ -std=gnu++23 -DAHC069_TIME=840 -DAHC069_FORECAST="$a" -DAHC069_EXCHANGE="$b" -DAHC069_PROACTIVE=1 -DAHC069_SEARCH_OPTION=15 "$out/v3.cpp" -o "$out/$c"
done
for x in '32 840 moderate' '64 840 far' '64 920 far920'; do
 read -r a b c <<< "$x"
 g++ -std=gnu++23 -DAHC069_EXTRA="$a" -DAHC069_TIME="$b" -DAHC069_FORECAST=0 -DAHC069_EXCHANGE=2 -DAHC069_SEARCH_OPTION=15 "$out/v4.cpp" -o "$out/$c"
done
python3 -B generate.py "$gen" "$out/dev" 6954301901 26
python3 -B generate.py "$gen" "$out/pilot" 6954334101 25
python3 -B generate.py "$gen" "$out/proactive" 6954372001 20
python3 -B generate.py "$gen" "$out/matched" 6954401601 18
"${pin[@]}" python3 -B measure.py "$tester" "$out/replay" "$out/dev/in" "$out/dev/meta.csv" "$out/dev.csv" \
 "anchor=$out/dev-anchor" "strong=$out/dev-strong" "now=$out/dev-now" "future=$out/dev-future" "wide=$out/dev-wide" "joint=$out/dev-joint"
"${pin[@]}" python3 -B measure.py "$tester" "$out/replay" "$out/pilot/in" "$out/pilot/meta.csv" "$out/pilot.csv" \
 "strong=$out/pilot-strong" "now=$out/pilot-now" "future=$out/pilot-future" "wide=$out/pilot-wide" "joint=$out/pilot-joint" "tile=$out/pilot-tile" "strong23=$out/pilot-strong23"
"${pin[@]}" python3 -B measure.py "$tester" "$out/replay" "$out/proactive/in" "$out/proactive/meta.csv" "$out/proactive.csv" \
 "strong=$out/pilot-strong" "future=$out/pilot-future" "joint=$out/pilot-joint" "pfuture=$out/pfuture" "pjoint=$out/pjoint" "ptile=$out/ptile"
"${pin[@]}" python3 -B measure.py "$tester" "$out/replay" "$out/matched/in" "$out/matched/meta.csv" "$out/matched.csv" \
 "strong=$out/pilot-strong" "moderate=$out/moderate" "far=$out/far" "far920=$out/far920" "joint=$out/pilot-joint" "pjoint=$out/pjoint"

