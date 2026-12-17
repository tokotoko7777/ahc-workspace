# AHC045 compact initial ordinal fitting; closed without adoption

Retained score and rank: **2,390,046,175,386 / 62nd-equivalent** on the previously run original 3,000. This directory does not replace that version or open the original cases. All statistics below are on new official-generator instances, **not** comparable ranking evidence. Prior full live failed because no bounded sample completed all 8; that work is archived separately. These are fixed-work experiments only, measuring CPU cost as a feasibility check (not wall-time benefit/adoption).

## Replace work: four shortened particles with exact limited repair

Keep four stock 56-gradient particles. Restart the other four from the very same first 32 updates (same denominator and original regularizer), then visit at most 96 currently worst sampled rank violations. For a target inequality, move only a city that belongs to one, not both, compared edges. Its selected axis gives an exact distance annulus condition for the target. Intersect conservative intervals for all previously satisfied inequalities, then verify each local exact canonical rank before choosing a coordinate. Each accepted local change keeps every previously satisfied relation and improves the active local quality; each individual particle may be retained or stopped without invalidating the others. Not a posterior or a global statistical optimizer.

Three cases per row, 240 questions each from the fixed old plan, two alternating repetitions. CPU ms medians for 8×56 stock / mixed four at 32 only / mixed four at 32+directed.

| Regime | Stock | Short mix | Directed mix | Directed max | All 6 under 78ms |
|--|--:|--:|--:|--:|--|
| M85 L8 W2250 | 32.392 | 26.560 | 36.027 | 37.527 | yes |
| M14 L9 W2450 | 43.379 | 35.332 | 48.103 | 50.172 | yes |
| M80 L15 W2220 | 119.855 | 98.284 | 145.740 | 205.197 | no |

The directed moves reduced ordinal gaps versus the short-only mix (9,175,831→9,124,328; 12,709,537→12,651,164; 22,535,122→22,501,623). In all these three tiny strata the stock gradient had smaller total gaps. No official/live road quality test of this arm. Stop instead of adding more cost to the old clock.

## Strictly zero normalized-float hinge elimination (speed-only; not adopted)

Use the monotone interval extrema in the exact normalized-float coordinate space, not an integer distance floor. The rounded high endpoint for the initial random anchor is bounded by the same additive expression at random draw 1; later iterates are clamped. For each pair bound the absolute components by rounded edge-interval differences and the monotone distance expression, rounding the resulting lower/upper outward. Only when the upper attainable value of the *smaller* edge is below the lower of the *larger* one can the exact computed old hinge never be positive. Preserve original regularizer degrees **and** all order of nonzero sums when compacting the vectors. As a separate check, the first version used a sufficient integer-bound gap with margin; the stronger proof/demo avoids using floor for the predicate.

9 dialogues ×2 alternating, each with 8×56 fixed plus a verifying replay: **bit-identical float coordinate pairs**, retaining old rounding too; 952,000 actual would-have-skipped terms were checked at all old optimizer updates and each was nonpositive. However the safely excluded constraints are small: 151/64,269 for M14, 144/46,373 for M85, 1,830/252,334 for L15. For L15 the initial stricter implementation removed only eight distance kernels and median fixed CPU was 118.075→125.769ms. This is not an adopted optimization.

## Logical transitive reduction (different gradient; not adopted)

If true keys are strict canonical (floored distance, edge endpoints), path implication in the oracle-derived DAG preserves all feasible total orders. Topological bitsets remove an arc only if already reachable through kept arcs to earlier successors. 512 randomized small cases check all-pairs exact reachability and that each retained arc is needed. Deliberate cycles are rejected. The example (larger,smaller) input { (9,6), (12,9), (12,6) } retains only (9,6), (12,9). Workspaces store O(V²/64) machine words where V is the number of distinct edge keys, so this implementation is for modest graphs. On the first nine cases, ranks drop 46,373→42,499 (L8), 64,269→56,435 (L9), 252,334→173,493 (L15); logical node/distances do not disappear.

The feasible order set is the same, but **the soft optimization loss is not the same** and redundant arcs can be valuable. Test this on a separate six fresh L15 cases, exact same 56 gradient updates and degrees, same fixed grouping and wiring. Random dropping uses the same number of retained arcs as exact logical reduction. Independent checker validates every output tree/size and real road length; exact small-group hypothetical later answers evaluated identically, not supplied to plans.

| Six new fixed cases, minimize | All arcs | Random same count | DAG |
|--|--:|--:|--:|
| Natural M/W, three L15 | 554,983 | 557,536 | 561,173 |
| M85 W2250, three L15 | 693,562 | 703,899 | 699,153 |
| Combined | **1,248,545** | 1,261,435 | 1,260,326 |

Worst vs old +4.6146%, 3W3L, full true cost +0.9435%. Full-order residual gap 35,779,775→65,276,212. Do not use these arcs as a proxy for preserving model quality; no time trial or holdout and no official 3,000. Together with the resource misfit of the first initial-coordinates design, conclude this research direction without replacing the best.

## Reproduce

Use compiled official generator at build/gen, from the [official task materials](https://atcoder.jp/contests/ahc045/tasks/ahc045_a); use C++23, no other flags.

```bash
mkdir -p build run
python3 src/make_directed.py
python3 src/make_probe_short.py
python3 src/make_pruned_gradient.py
python3 src/make_gradient_envelope.py
python3 src/make_dag_quality.py
g++ -std=c++23 src/ordinal-short-probe.cpp -o build/ordinal-short-probe
g++ -std=c++23 src/pruned-gradient-probe.cpp -o build/pruned-gradient-probe
g++ -std=c++23 src/gradient-envelope-probe.cpp -o build/gradient-envelope-probe
g++ -std=c++23 src/ordinal-dag-probe.cpp -o build/ordinal-dag-probe
g++ -std=c++23 src/dag-quality.cpp -o build/dag-quality
./build/ordinal-dag-probe test
python3 src/fresh.py shortProbe-med 3 --M 85 --L 8 --W 2250
python3 src/fresh.py shortProbe-big 3 --M 14 --L 9 --W 2450
python3 src/fresh.py shortProbe-wide 3 --M 80 --L 15 --W 2220
for c in shortProbe-med shortProbe-big shortProbe-wide; do
  python3 src/probe_short.py "run/$c" "run/$c-probe"
  python3 src/pruned_gradient_probe.py "run/$c" "run/$c-zerograd"
  python3 src/gradient_envelope_probe.py "run/$c" "run/$c-envelope"
  python3 src/ordinal_dag_probe.py "run/$c" "run/$c-dag"
done
python3 src/fresh.py dagD15-random 3 --L 15
python3 src/fresh.py dagD15-med 3 --M 85 --L 15 --W 2250
for c in dagD15-random dagD15-med; do
  python3 src/dag_quality.py "run/$c" "run/$c-quality"
done
```
