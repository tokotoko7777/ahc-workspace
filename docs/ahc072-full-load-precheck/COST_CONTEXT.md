# Whole-output scale and cost: retain as research

This uses the same 11 developmental instances as the initial tributary study and the reversible screen, not an independent test or a new seed set. The previously frozen 371st-equivalent solution is unmodified. There is no new runtime experiment or formal run.

## What the retrospective 12 moves mean

The stronger completed chain/direct prefix has 439 moves. The fixed-two + guarded variable-merge portfolio has 427. Thus the 12-move advantage is 2.73% of the **short constructed prefix**. Add the exact same **simple** feasible suffixes (20,955 moves total) in both versions and the comparison is **21,394→21,382**, or **0.0561% of those complete outputs**. These outputs are deliberately not produced by the competitive incumbent. Their identical continuation is useful for proving local gains; it does not show whether the protected 1.45s producer can use this prefix without changing or weakening some of its later routes. The separate historical same-2,000 solver averages about 311 moves, but neither that mean nor the prior long benchmark's ~741 moves is a legitimate rescaling of this 11-case improvement into the expected rank.

## Added work, not a same-time decision

Movement BFSs from the fixed ledger, exact work over these 11:

| Component | Path BFS | Expanded states | Examined edges | Diagnostic process CPU |
|--|--:|--:|--:|--:|
| Fixed two deliveries (must complete first) | 1,776 | 277,908 | 1,130,104 | 64.805ms |
| Optional merge after safe screening | 1,824 | 161,219 | 660,469 | 64.408ms |
| Screen itself | no packet BFS | — | — | 0.019ms |
| Combined movement work | 3,600 | 439,127 | 1,790,573 | 129.232ms |

The optional component averages 5.86ms per case, about 0.40% of the old 1,450ms engineering budget **if the fixed-two producer and geometry already exist**. In a separate fixed-clock measurement of preparation on the same inputs (five process-CPU repeats, per-board medians), full floor distances from 3,007 sources across 11 plus cluster selection, fixed candidate tape and fallback preparation take another 75.350ms (6.85ms/case). The artificial simple finishing paths were excluded; they are not a part of a genuine prospective integration. Full extra fixed-two, screened merge and preparation would therefore be **204.582ms / 11 = 18.60ms each**, or about **1.28%** of 1.45s, before any separately necessary line arm/cross-check work or changes in production batching. This is a cost estimate made by summing diagnostic CPU measures, not an exclusive same-deadline run and not a percentage of measured full-solver CPU.

Without evidence that savings transfer to the incumbent, the cost-to-benefit ratio does **not** justify a new exclusive time slot here. Closed as research: keep the prior solution and the reversible full-packet connectivity filter. Its reusable lesson is to propagate a hard terminal movement constraint into candidate generation before allocating a larger search, while keeping the previously verified fallback intact. This small counterexample does not support redesigning the entire existing solution around the branch.

Per-input prep clocks are in [preparation-cost.csv](results/preparation-cost.csv); its five-repeat observer is [preparation-cost.cpp](src/preparation-cost.cpp). The [prefix and whole-output portfolio](../ahc072-initial-tributaries/results/portfolio-diagnosis.csv) and [identical-output work](results/fixed.csv) supply the move/work figures.
