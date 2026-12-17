#!/usr/bin/env bash
# Run only under the shared exclusive lock on CPU8. No timing, real inputs, or external assets.
set -eu
cd "$(dirname "$0")/.."
sha256sum -c frozen/BEFORE_SOURCE.sha256
umask 022
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
log=evidence
test -d "$log"
g++ -std=gnu++23 -Wall -Wextra -Werror src/toy.cpp -o "$tmp/toy" >"$log/build.stdout" 2>"$log/build.stderr"
"$tmp/toy" < frozen/fixtures.txt > "$log/cpp.tsv" 2>"$log/cpp.stderr"
python3 src/exhaustive_oracle.py < frozen/fixtures.txt > "$log/oracle.tsv" 2>"$log/oracle.stderr"
cmp "$log/cpp.tsv" "$log/oracle.tsv" >"$log/exact_diff.txt"
python3 src/assert_claims.py "$log/cpp.tsv" >"$log/QA.txt" 2>"$log/claims.stderr"
cat "$log/QA.txt"
