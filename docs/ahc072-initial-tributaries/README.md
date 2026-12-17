# AHC072: two initial tributaries with one shared suffix to the nest

**Prespecified developmental gate failed.** Earlier 371st-equivalent main result remains protected. Genuine 2,000 inputs, historical scoring matrix, and new standings estimates were not used. The comparison concerns absolute move counts on a fixed starting-board subproblem, with official Rust and independent full replay. No participant source, manual submission, paid computation, or relative-score claim.

## Initial construction, not a postprocessing window

Choose 6–8 same-color initial slimes on two geographic tributaries that could naturally feed a downstream cell. No groups or movement footprints from a completed solution are used. Keep the chosen starting set fixed in all variants. Equal 24 offered candidates per variant:

1. A single chain, strongest static-floor-ranked pickup orders, with exact physical replay for each order.
2. Two independent drop-offs with a fixed group split and A then B.
3. The same split and the same pickup-order tape as 2, but have both groups come to a fixed meeting cell before delivering their joint tower.
4. The same split, pickup-order tape and A-then-B arrival order, varying only the meeting cell by the tape entry. This is a same-candidate-count comparison, not optimization over all locations, and no arbitrary endpoint/arrival-order freedom is enabled.

A leg starts from the actual board left by the previous leg. While transporting one whole ordered cargo, the packet graph may stand on stationary tower tops without picking them up. In a joint branch, B may not borrow the parked A meeting tower before the real merge. Check complete post-merge board against unchanged other towers plus the exact ordered joined load, including capacity before a nest can consume anything. Finish each variant with the same footprint and selected-color return count; append the **identical archived legal finishing moves** per input to enable official full verification. This simple common finish is not the incumbent full solver; credit only the prefix difference.

The synthetic cross proves an opportunity. Among all **720** chain orders, best 17; among all **36** fixed-split order pairs, best direct 20 and fixed merge **14**. The normal 24-slot algorithm obtains 17/20/14/14 on that construction, independently and officially verified. Another unit case shows why static geometry alone is insufficient: using a future-consumed support makes a supposed 2-step leg, whereas literal replay without it needs 3, and rejects the stale operation. Synthetic cases never enter the development scores.

## New official-generator fixed comparison

| From the input, prefix commands ↓ | Chain | Fixed two direct | Fixed meeting | Variable meeting | Stronger chain/direct per case |
|--|--:|--:|--:|--:|--:|
| 5 ordinary | 175 | 217 | 177 | 173 | 175 |
| 6 dense 20×12 | 405 | 336 | 398 | 395 | 264 |
| All 11 | 580 | 553 | 575 | 568 | 439 |

All **44** scored outputs are legal and clear the board; official and independent replays agree exactly, including unchanged complete ordered footprint, received counts, the same suffix byte for byte per case, and the joined state when selected. Every arm offers 264 candidates; chain/fixed-merge/variable-merge each form 240 actual prefixes, fixed two direct forms all 264. The candidate is not speed-selected: compared with strong control, fixed merge fails and variable merge fails. In dense cases variable is 4W/1T/1L and saves 10 moves on the five nonfailure cases, but the loss on the remaining case is **141** moves, giving a net **131 worse**. Do not discard it.

### Where 8 slimes could not finish

On dense 0002 fixed and variable both made a legal first branch and a valid 8-slime joined tower in **all 24** attempts, but **none** could bring it to the real nest. The existing initial piles block the only paths for an 8-slime whole packet: every one-step landing has to be on empty floor, because height is checked before home returns; at an empty base it leaves no spring support. In the state once those eight initial cells are freed, the empty-floor component to the nest excludes the fixed merge and all seven attempted variable meeting sites. The chain also fails in all 24 options (five last-pickup sites, all outside that component); the fixed 4+4 delivery has all 24 legal. The 197 after failure is the legal independently verified **single-slime fallback**, not a long successful merge. This is an endpoint capacity proof, not a time/beam budget explanation.

### Retrospective safe fallback, not new adoption

Use the already verified fixed two direct result only when variable merge formed zero legal candidates. This reuses identical archived bytes, not new experiments or a newly approved gate. The resulting prefix totals are **173 ordinary, 254 dense, 427 total** versus strong control **175/264/439**. Taking the minimum of fixed two direct and variable merge gives the same numbers on these 11. A larger per-case minimum across all of chain, direct split, and variable merge totals **168/254/422**. These diagnostics intentionally count the failed case and the extra work.

| Portfolio work on these 11 | Offered | BFS calls | Expanded states | Transitions | Process CPU (arm work only) |
|--|--:|--:|--:|--:|--:|
| Direct split only | 264 | 1,776 | 277,908 | 1,130,104 | 68.509 ms |
| Direct split + variable merge | 528 | 3,816 | 446,315 | 1,819,018 | 141.294 ms |
| Strong old minimum (chain + direct split) | 528 | 3,552 | 443,329 | 1,806,120 | 124.351 ms |
| Chain + direct split + variable merge minimum | 792 | 5,592 | 611,736 | 2,495,034 | 197.136 ms |

Common geometry and suffix excluded from these fixed-work timing columns. No same-deadline performance claim. Keeping the best already found legal baseline would protect its cost; it does not prove retaining the improvement under fixed total time.

## Separate next gate, only if warranted

Precompute the empty-floor connectivity certificate for any attempted full-load arrival. When a full-eight tail cannot reach its unchanged nest from a proposed merge, skip it **before** constructing the two branches; preserve the fixed split or the stronger old path already obtained. On a truly fresh cohort, predeclare this cheap screen and a same-work old arithmetic/extra-construction control before measurement, and keep the baseline producer's own competitive suffix. Do not turn these post-hoc portfolio figures into an adoption or tune density/size on these same 11. No larger location/order freedom has been mixed into the present comparisons.

## Reproduce

Build official gen/vis from [official archive and prior provenance](citations/OFFICIAL_EVIDENCE.md) into build/. This is an offline GNU C++23 (source-local O3) experimental initial constructor. It returns four actual complete plans, not a release solution.

```bash
sha256sum -c FREEZE_SHA256SUMS
mkdir -p build
g++ -std=c++23 src/initial-single.cpp -o build/initial
g++ -std=c++23 tests/tributary-test.cpp -o build/unit
./build/unit run/synthetic
g++ -std=c++23 src/footprint-diagnosis.cpp -o build/footprint-diagnosis
python3 -B src/gen_fresh.py run/fresh build/gen > run/check-manifest.csv
cmp run/manifest.csv run/check-manifest.csv
python3 -B src/measure.py .
python3 -B src/report.py run/fixed/scores.csv
python3 -B src/portfolio-diagnosis.py run/fixed/scores.csv
build/footprint-diagnosis run/fresh/dense/in/0002.txt
```

[Fixed scoring rows](results/scores.csv), [preregistered report](results/decision.txt), [failure geometry](results/footprint-diagnosis.csv), [retrospective portfolio](results/portfolio-diagnosis.csv), and [full command outputs and traces](results/outputs-and-traces.tar.gz).
