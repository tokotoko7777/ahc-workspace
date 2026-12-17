# AHC031 varying a shared internal boundary jointly with noncontiguous assignment

**Fixed developer work, not promoted.** Keep the [flexible-rails incumbent](../ahc031-flexible-rails/README.md), 303,774,444 total absolute cost / 460,317,859,562 relative points and 102nd equivalent on the previous genuine 2,000. The older temporal-spine version is 134th, not the incumbent. Leader saharan 1,722,250,219,489, gap 1,261,932,359,927 under the previously verified common denominator. Incumbent single-file SHA256 5a76c17bf57b6f97b2e1baa62e54e1652f58d79f02b0d170059dc371e92e39a2 (same audited Git blob). [Official rules/tools](https://atcoder.jp/contests/ahc031/tasks/ahc031_a), tools archive SHA256 20ca7cfc237ddd37a2ec5cffcaa126b3b47fa1e1d2bd99cfe15066e05e3315fc. No authentic inputs, other contestants' code, or external submissions. Existing width, room counts, time-dependent reuse, area floors, and prior stress reversals were reviewed before designing a different fixed form.

## Representation and exact cost

A pair of neighboring strips occupies a legal rectangular region, with unchanged outer rectangle over a 2–5-day episode. Detect this from the old actual output, in both orientations. A candidate width is a common internal cut across the entire episode, with 1–5 alternative positions proposed from old width and the ceiling height breakpoints on both sides. This is a local persistent width change, not the affected-day independent width changes of the old spine. Each day's up to 12 room labels may be put in either strip, not restricted to a contiguous run of sorted ranks. At a fixed width, find all area-only candidate subsets exactly. When demanded heights sum above available height, the first one-unit cut for an eligible room costs its current remainder and later units cost a full strip width; consume the lowest remainder first. For the short list, use the existing ordered-cut DP with real neighboring wall rewards. Different seed or fixed-test identity never affects the algorithm.

Three arms each generate 24 region candidate states per eligible window/day, plus a common unchanged baseline state. Keep the old cut and redistribute only (fixed-width); choose among widths but hold the old membership (width-only); or choose a single shared width with day-specific membership (joint). Each region's time path uses exact conditional area penalty and exact symmetric differences of **wall unions**; adjacent intervals are merged before comparisons. A horizontal wall overlaps an old one only on the common segment, and the internal vertical wall changes position only where the window boundary actually changes. Opposite sides of the window are priced from the original neighboring complete day, clipped to the patch's open interior. Because the exterior and the whole outer boundary are unchanged, every selected local difference was asserted equal to a complete whole-hall recalculation. Each per-case arm chooses its one best independent window; this is not a multi-window optimized full solution. The 12 fresh cases are split beforehand into six natural, three tight (D32,N45,E3200), three dense (D23,N32,E10000).

The old plan remains admissible at all times. Whenever the whole-day known slack is below 12,000, no state may increase that day's area shortage, even if wall costs would go down. Joint excluded 1,576 such candidate states. The rule is independent of testing outcomes and still applied at final output. Tests: 7,288 wall-set comparisons against unit segments, 600 window paths against full enumeration with variable end effect, 15,917 rail-subset area values against direct enumeration of every positive length. Every output (12 protected plus 36 arms) is checked legal with a full partition, and exact official Rust/independent Python costs agree.

## Measured results (absolute costs; lower is better)

| New cases | Protected old | Fixed-width only | Width only, old membership | Joint |
|--|--:|--:|--:|--:|
| Natural 6 | 340,748 | **338,980** | 339,558 | 339,254 |
| Tight 3 | 3,255,716 | **3,181,718** | 3,252,466 | **3,181,718** |
| Dense 3 | 622,006 | **610,662** | 621,806 | 612,331 |
| All 12 | 4,218,470 | **4,131,360** | 4,213,830 | 4,133,303 |

Joint does not beat fixed-width on **any** complete case; never advances to an independent or matched-time gate. Fixed-width improved seven cases total; one tight case did not contain any admissible 2-day patch in these shapes, and was unchanged in every arm. The joint best window used a different common cut in three of sixteen tight windows, e.g. one movement by one cell improved a single window by 40,058 versus 6,042 for fixed-width. All three local wins are real full-plan deltas from the same baseline, but another fixed-width window superseded each per-case. None of the final joint or fixed-width outputs has a shifted common cut. Caution: this is not evidence that every local cut move lacks promise; the tight window examples show the opposite.

For fixed-width and joint alike, tight area shortage costs drop 1,863,600 → 1,790,500, and dense 7,900 → 200; natural remains 0. Fixed-width saves more horizontal wall in natural and dense while final vertical difference remains identical. No adoption based on raw improvements over the unmodified baseline alone. See [fixed-width ablation](FIXED_WIDTH_AUDIT.md) for the incumbent's existing moves, largest-case exclusion, and the unequal budget caveat. All matched candidate provision is 9,096 states and 18,192 exact strip-fit calls per arm. Fixed-width / width-only / joint measured DP cell counts 60,687,825 / 60,647,520 / 60,627,608, enumerated subsets 260,314 / 0 / 1,561,884, fixed process CPU 1.359 / 1.179 / 2.317 seconds summed over 12, maximum per-case joint 0.468 seconds. Common width pre-screen took 65.5 ms wall total. Individual fixed clocks are recorded and are **not** official or exclusive whole-solver timing. Different masks and transition counts mean equal candidate counts do not make equal total work.

Next if resuming: test a qualitatively less expensive change that keeps some old boundary edge length, such as retiling two small vertically adjacent slabs inside a protected outer rectangle so an existing wall retains one half despite a new junction. Do not retune this complete full-height wedge or claim a rank improvement based on these dev cases. Protected code and authentic data remain untouched.

## Reproduce

Build official tool gen/vis into build/gen and build/vis from the linked package. GNU C++23, no extra performance flags; the original standalone includes O3. A recaptured old clock-limited output can vary; use matching results/wedge-*-reference originals and capture CSV to replay the exact fixed experiment without re-capture.

```bash
mkdir -p build run
g++ -std=c++23 src/incumbent.cpp -o build/incumbent
g++ -std=c++23 src/wedge.cpp -o build/wedge
g++ -std=c++23 tests/wedge-unit.cpp -o build/wedge-unit
./build/wedge-unit
python3 src/gen_fresh.py run/wedge-natural 6
python3 src/gen_fresh.py run/wedge-tight 3 --D 32 --N 45 --E 3200
python3 src/gen_fresh.py run/wedge-dense 3 --D 23 --N 32 --E 10000
for c in wedge-natural wedge-tight wedge-dense; do
  mkdir -p "run/$c-capture"
  cp "results/$c-capture.csv" "run/$c-capture/capture.csv"
  cp "results/$c-reference/"*.out "run/$c-capture/"
  python3 src/measure.py "run/$c" "run/$c-capture" "run/$c-fixed"
done
```

To independently recapture instead, run `python3 src/capture.py "run/$c" "run/$c-capture"` before measuring; the incumbent is clock-limited, so that constitutes a different acquisition.
