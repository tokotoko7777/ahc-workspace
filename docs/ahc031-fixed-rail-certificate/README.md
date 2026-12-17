# AHC031 fixed-width certificate: one day, both adjacent days protected

**Fresh solver deadline comparison not run here.** The incumbent remains the [102nd-equivalent flexible rail](../ahc031-flexible-rails/README.md) from the original same 2,000. No official test seeds or opponent solutions opened. This is a fixed-work follow-up to the [rejected joint wedge](../ahc031-joint-rail-wedge/RESULTS.md), using the very same 12 new development fixtures as diagnosis, not independent adoption data.

## Structure

On one day, reassign rooms across adjacent rails of fixed width, over an unchanged outer rectangle. For given room labels and strip width, the shortage-minimizing positive lengths can be realized without DP: start at integer ceiling heights, shrink first where the price is the remainder, then width per remaining unit. If there is free space, distribute it without adding shortage. Keep all walls outside the pair and the divider unchanged. Clip the neighbor walls to each rail, totaling the two overlaps (missing time endpoints excluded). For `k` new cross-cuts in one rail, the sum of the largest `k` rewards is an upper bound on cut credit, even when achieving some of them simultaneously is impossible. Therefore:

- Let `Amin` be exactly achievable minimum area penalty, `deg` the number of neighbor days, and `L` the total length of the new transverse cuts. Their cost, ignoring the common fixed-neighbor wall length, is at least `Amin+deg*L-upper_credit`.
- The min-shortage witness pays **at most** `Amin+deg*L` even with zero overlap. That is not a guarantee under changed surrounding days; here, choose the better parity of changed days and keep opposite-parity days fixed. No candidate completes a new room partition outside the existing pair rectangle.
- The exact arms compare the same deterministic order of candidate masks with strictly lowered area minimum. One fully fits all and the other skips only when the valid lower bound cannot beat that day's already found challenger. Exact means the minimum for a fixed supplied order before the existing no-increased-shortage guard, not enumeration of orderings. The guard is a filter common to both exact arms. The constructive arm uses only guaranteed candidates, choosing one by upper bound for each pair and without any fitted wall DP.
- Screen up to 32 most area-debt-bearing day/pair combinations from the frozen incumbent. A single-day pair need not exist on both adjacent days. This is why a frozen tight case with no stable two-day wedge can now be improved. Do not use these input identities or counts as run-time eligibility features. The experiment ignores area-neutral proposals by design, so zero-shortage cases are not addressed.

Synthetic testing in `tests/exhaustive.cpp` compared against full positive-length enumeration and literal unit-cell neighbor rewards: 760 layouts, 21,850 masks, 7,720 prunes with **zero false exclusions**, and 13,644 witnessed bounds with **zero false certifications**. This verifies the conditional bound; it does not verify multi-day pruning.

## Same proposals, fixed work

The protected output and both one-day approaches all tile the hall. Official Rust and independent wall-bitset replays agree on all 12 outputs in both reproduction drivers. Exact with/without pruning and the certification-only arm were all byte-identical on these 12, but a cheaper witness is **not in general** the optimum once wall rewards vary.

| Development fixtures | Protected old | All three resulting arms |
|--|--:|--:|
| Natural 6 | 340,748 | 340,748 |
| Tight 3 | 3,255,716 | 3,094,307 |
| Dense 3 | 622,006 | 614,910 |
| Total 12 | 4,218,470 | 4,049,965 |

Old comparison 5 wins / 7 ties / 0 losses; 168,505 absolute cost reduction, 100,939 after excluding largest gain, and 169,500 of area-penalty improvement. All measured gains are from the 6 dense inputs whose incumbent's branch reserves only 53ms. Three strongest tight case savings are 50,520, 43,323 and 67,566. A zero-shortage stress case had nothing to repair. No exploratory output raises area penalty. All results are conditional on still getting the original layout into the repair stage.

- These 12 generate 71,300 legal complementary masks, 128 of which improve the exact area minimum relative to the still-unchanged day's area. Against that original incumbent alone, 124 already give a strict zero-overlap guarantee; **none** of the 128 is pruned by the initial lower bound. The gain of the dynamic filter only appears once a better state has been reached.
- Same 128-proposal tape, with and without the dynamic lower bound: 77 (60.16%) avoid the two strip fits; 256→102 fit calls; 1,372,675→548,679 exact DP cells. The solver work calls are equal to the stored records, and each exact arm is repeated six times, alternating the order, affinity CPU8. Time quoted is process CPU; among the dense six, summed median arm time plus measured common scan/generation: 34.933+25.124=60.057ms unfiltered, 34.933+19.783=54.716ms filtered. The greedy certificate-only diagnose has just 58 length realizations on the twelve; including scan on its one-shot run, maximum observed CPU was 45.406ms. Resource contention can shift fixed clocks; these are not matched-time solver results, not the incumbent's 53ms budget, and not an exclusive wall-clock adoption test.

## Next comparison and data discipline

The add-on may be well worth trying, but remains extra compute; no standings claim. A follow-up needs frozen new natural (including sparse widths), near-full and dense strata. Predeclare unchanged incumbent (2,380ms), strongest incumbent with **45ms more** (2,425ms), fixed 2,380ms candidate replacing just the late 45ms, and a same-schedule computation-only shadow. Record at least one same-prefix no-patch contrast. Keep original early phase thresholds and fallback open; if the area repair is incomplete, keep the old legal output and any already verified finished day moves. Cap inner candidate enumeration by real time and preserve the old legality/area margin when selected area postprocessing starts late. If the different dense/sparse or maximum-loss conditions fail, keep the prior release. No genuine 2,000 or rank reranking until a separately frozen independent run passes.

## Reproduce

The [sibling wedge stage](../ahc031-joint-rail-wedge/RESULTS.md) contains the deterministic fresh generator, exact captured fixtures, official-package URL and hashes. Generate the three cohorts using that stage's commands (place its official gen/vis in its `build/`). No recapture is necessary; the saved reference outputs are used and SHA-checked.

```bash
base=$(cd ../ahc031-joint-rail-wedge && pwd)
g++ -std=c++23 tests/exhaustive.cpp -o "$base/build/fixed-rail-envelope-unit"
"$base/build/fixed-rail-envelope-unit"
g++ -std=c++23 src/diagnostic.cpp -o "$base/build/fixed-rail-envelope-diag"
g++ -std=c++23 src/matched-exact.cpp -o "$base/build/fixed-rail-envelope-matched"
python3 src/run-diagnostic.py "$base"
python3 src/run-matched.py "$base"
```

The stdout scores/digests and counters are recorded in [constructive](results/frozen-dev-diagnostic.csv), [matched exact](results/matched-dev.csv) and [unit tests](results/exhaustive.txt). Fresh stopwatch values may vary; SHA digests must not.
