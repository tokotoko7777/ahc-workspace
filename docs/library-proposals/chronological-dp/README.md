# AHC023: two reusable exact chronological speed proposals

Both headers are source-portable GNU C++23, no special runtime,
and independent of an individual task's board. example.cpp shows
chronological tie behavior and one dynamic insert/erase. Test via
g++ -std=gnu++23 example.cpp -o demo && ./demo and likewise the
two standalone test_monotone_*.cpp. Decompress the three *.cpp.gz
for the two integrated tests; build with the same command.

- Monotone predecessor prefixes: artificial 1,198,510 independent
  DP decisions, 70,548 mandatory resets, 99,977 reference ties.
  Generic candidates 11,635,402 → 5,672,268. For 45,600 actual
  field-calendar DPs, exactly the same selected masks and edits;
  10,865 strict improvements, 237,416 identical cut queries.
  Original 6,667,484 versus 4,357,928 actual successor/bonus calls
  (−34.64%), no wall or CPU claim.
- Dynamic monotone stock: 984,150 exhaustive update/undo operations,
  810,000 sequential rolling updates, 1,515,744 hypothetical edits,
  397,915 updates with no crop change and 151,362 64-day boundary
  crossings. Exactly 122,400 integrated evolving proposals;
  35,805 made edits, 7,791 raw improvements. Output receipts match
  in every artificial board; old 147,254 full-row builds were
  replaced by 238,396 local updates. Nonuniform operations, not
  a claim that 238,396 operations are faster than 147,254 scans.

season_dynamic_stock_field.cpp accepts mode setup plan sky dynamic:
mode 0 uses old destructive field DP, mode 1 uses the quiet exact
field DP; sky=1 enables prefix frontier plus neighbor date masks;
dynamic=1 enables incremental stock only with mode 1. Negative
setup/plan values specify proposal counts, not wall time. The strict
next test uses old dev3 only, fixed 20,000/50,000 work at one shared
timed slot, output bytes, random trace counters, official and
independent judges, followed by separate equal-clock score testing
if speed transfers. No V1 protected case or scored input was read
for these proposals. Not applied to the official or current V3 solver.

## Shared library feedback

| Problem | Component | Friction | Workaround | Status |
|---|---|---|---|---|
| AHC023 | calendar-field DP | every calendar edge still scanned earlier times, including chronologically dominated values | monotone prefix frontier + mandatory-day reset; union neighbor date bitsets for eligible days | exact artificial; time pending |
| AHC023 | immutable monotone stock prefix/marginal | dirty rows rebuilt after each tiny slot edit | maintain spare prefix on an affected range, exact missed successor, cached area | exact artificial; time pending |

Prefix dominance needs nonincreasing bonus by predecessor, and the
dynamic stock matches fixed-D nested thresholds only. It is not a
general graph matcher. Library candidacy does not imply score adoption.
