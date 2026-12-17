# AHC048: same-recipe moving seam, frozen independent gate

Separate source from the failed 5-arm development; pipeline is exactly the existing
legacy q scheduling and integer policy under the same 2400ms deadline.
No extra q, no coarse startup, no new KD builder, no residue DP, no split exact repair,
no high-q/folded geometry. Same renderer proved with 1707 exact small plans and 120
official/independent outputs. The **only** candidate behavior change is rendering the
same completed original fraction recipe with the compact moving seam and using it
only if strictly better than the old output using the same integer incumbent.

Arms in one GNU C++23 executable: strong old (ordinary candidate startup <=255ms
target and full integer remainder, no renderer); shadow (generates the same new
geometry as render and computes score but publishes the unmodified selection);
render (may publish the verified moving seam). Each run stores the existing integer,
existing best using old walls, actual output, and any original/new fractional output
separately. Old does not run moving renderer. In shadow/render compare both fractional
outputs from the exact same recipe and integer run, verify every output by official
Rust + independent bitset scorer (deduplicate only within the exact input).
Fractional rendering pair, where present: same RGB in delivery order (1e-10 per component),
equal total/rounded color error, nonincreasing
pours and ops, absolute improvement exactly D times saved pours, no T overflow.
No legacy fraction means same-run actual/common/integer are byte-identical; no extra
wall generation in no-fraction cases. In separately timed runs compare external
performance and failure-to-complete-initial-fraction rates rather than assuming equality.

48 new official-gen inputs using fixed cohort labels and known-seed exclusions before
scoring. Natural34, highD8 (K12/T64000/D2500 x4 and K20/T60000/D3500 x4),
short6 (K6/T4000/D1600 x3 and K17/T9000/D900 x3). All included. Exact original
2,000 remain closed. Exclusive lock and CPU6; old, shadow and render case order rotates.
Short repeats: after r0, old and render twice more, AB/BA opposite order, with all raw
runs retained. Thus 168 executions. r0 remains the primary gate, the median does not
replace an r0 decision. All r0 comparisons pair the same inputs; no choosing seeds or
rerunning bad results for adoption. Logs include old vs new draw milliseconds, integer
incumbent and policy counters, material savings, and actual total wall/CPU.
 
Both comparisons are required (render r0 vs external old r0 and external shadow r0):
 - all costs at least 0.75% lower and at least 8 wins; remain lower removing greatest
   saving; every r0 case <=3% relative absolute-cost increase;
 - natural cost at least 0.15% lower and at least 4 wins, remain lower removing greatest
   saving; highD at least 2% lower with at least 5 wins, also lower after removing greatest;
 - short cost at most +0.2% vs either control for r0, and render vs old per-case
   short medians at most +0.2% aggregated, with no median case >3% worse.

Render r0 individually vs that run's existing best also at least 0.75% lower overall and
8 wins, natural 0.15% lower and 4 wins, highD at least 2% lower and 5 wins, each still
better removing the greatest saving. Every run's same-execution final must be <= existing
best <= integer, all official and independent scores agree, all same-recipe paired
comparisons satisfy the above tolerances, all wall <=2.55s.
Short no-fraction invariant and three-output equality required in every run, not merely
objective ties. Raw run-vs-run differences and iteration counts on short reported separately.
Pass means eligible for a separate exact contest re-evaluation with parent, not adoption
or a rank claim. Any failure preserves the official 116-equivalent result.
