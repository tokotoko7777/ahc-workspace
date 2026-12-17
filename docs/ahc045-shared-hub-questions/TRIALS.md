# AHC045: early two-hub question packing (not adopted)

Official task: https://atcoder.jp/contests/ahc045/tasks/ahc045_a . Incumbent 62nd-equivalent 2,390,046,175,386 on the authentic 3,000 is unchanged. These 18 are newly generated development cases, not contest inputs. No wall-time quality or ranking claim.

A public coarse grouping gives each uncertain city a candidate within its group and up to three in other groups. Group potentially consequential boundary comparisons by their same two endpoint hubs. Put several cities in a single question and predict exact coverage on a seed-fixed uniform rectangle panel. A known rank requires one candidate edge actually on the path ending at the other endpoint, and the other edge absent from the canonical MST. Rank is compared by (integer floored distance, min ID, max ID). No counts for merely appearing in the same question, for duplicate proofs, or for similarity. The judge/measurement only uses true positions after the public plan and never feeds true distances back to the solver.

Compare a fixed 64-question prefix, full old, old trimmed to the same per-question vertex count, and hub-packed. Remaining questions in fixed-partition mode are identical old public rank-4-plan windows, preserving Q. In the separate regroup mode, only the early 64 questions are provided and the same fixed-work grouping and wiring code decides from scratch. The known exact-MST small groups in reported `post_small` use their actual minimum solely as an evaluation of a future exact query; identically on all arms and not available to planning. The 216 submitted-to-the-independent-checker trees have valid sizes, all cities once, and are spanning trees. Not live official interactive solves: official tools only generated inputs. CSVs separately hold plain roads and full hindsight grouped MST lower bounds.

| Stratum | Old / equal-volume / packed distinct exact target proofs | Old / equal-volume / packed true roads after regroup & common wiring |
|--|--:|--:|
| Natural 6 | 535 / 331 / **588** | **1,357,037** / 1,377,640 / 1,388,661 |
| M85 L6 W2250 | 492 / 447 / **529** | 2,293,870 / **2,279,694** / 2,296,072 |
| M158 L8 W2450 | 625 / 531 / **636** | **2,032,778** / 2,064,705 / 2,084,240 |

Every proof was checked against the hidden key by the evaluator. The prespecified importance score of unique proofs is +24.34%, +42.98%, +23.90% over old; nevertheless the true objective worsens in all three strata, worst +9.5701% vs old and +5.3335% vs equal-volume. In fixed-membership mode natural improves only −0.086%; M85 and M158 worsen +0.406%/+0.208%. The score target needs broader coordinate information than these manually selected boundary rankings; **do not use hub-packing**.

An independent effect from `../ahc045-ordinal-coordinate/` is promising if applied *before* grouping, with no question change: on the equal full old questions, initial bounded fitting + fixed regroup / wiring 5,683,685→5,479,574 (−3.59%, 17W 1L, largest loss +0.1904%), hindsight true grouped MST 4,421,275→4,337,814 (−1.89%, 13W 5L). With fixed coarse groups and full same dialogue, the diagnostic is 5,586,698→5,451,659 (−2.42%, 17W1T). This is intentionally not an unconditional replacement of final roads, which failed on natural seeds in the separate study. Test initial-only calibration on fresh broad pools and the incumbent's actual query count with equal work and wall-time controls.

## Reproduce
Build the official generator in `build/gen`, copied from [official tools](https://atcoder.jp/contests/ahc045/tasks/ahc045_a) or built from their original archive (`04fd39228e33fe273d45b5e2978b9b1073d61459f493e51a8dd211a6d3677dcd` here).

```bash
mkdir -p build run
g++ -std=c++23 src/hub-question.cpp -o build/hub-question
g++ -std=c++23 src/hub-wire.cpp -o build/hub-wire
python3 src/fresh.py hub-mixed 6
python3 src/fresh.py hub-mid 6 --M 85 --L 6 --W 2250
python3 src/fresh.py hub-crowd 6 --M 158 --L 8 --W 2450
for name in hub-mixed hub-mid hub-crowd; do
  python3 src/hub-measure.py "run/$name" "run/$name-diagnostic"
  python3 src/study_hub.py "run/$name" "run/$name-diagnostic" - "run/$name-wire"
done
```
