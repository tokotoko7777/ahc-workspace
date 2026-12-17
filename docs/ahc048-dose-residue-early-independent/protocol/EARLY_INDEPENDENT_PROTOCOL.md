# AHC048 early actual-spend candidate: independent gate

Frozen source sha256 fb0359bdbbdaf2de87dff166e9be92eb1227fc00d975827aff3c9faac867a4c2
and binary 9f04eefc210b27fd947568365d6c2f33381e0b5f4f53d9ad02a5159e0cae4a
from the earlier 18-case development. No implementation changes. Official gen IDs are salted
by the exact cohort name, with an assertion excluding all formal seeds, public IDs 0..4999,
all earlier known own published seed manifests and all current run-trial lists. Cohort sizes and
order fixed: natural42, highD(K12/T64000/D2500)4, highD(K20/T60000/D3500)4,
short(K6/T4000/D1600)4, short(K17/T12000/D900)4. No cases selected by a result.
No original official 2,000 case inputs or outcomes may be opened for this experiment.

Three arms, single executable: old (full deadline, no DP), shadow (same early DP,
discard its result), early candidate (adopt only if better than that run's own best
unchanged fractional or integer output). Common cap 2.400 s and no early branch
unless the unmodified fractional plan was actually produced. Every invocation stores
integer incumbent, same-run earlier Best, actual result, and iteration counts, terminal
mode, wall/CPU time, work and cost. The direct proof of never deteriorating relative to
that same run is separate from actual old/shadow quality at the same deadline.
Independent scorer and official scorer both apply to each output (cache by SHA only
within one input). No-fraction final/common/integer must be byte-identical in each run;
no-fraction also implies zero DP trials/elapsed in all arms. These short fixtures all
take the same no-fraction predicate and the same integer deadline in every arm.
Nothing guarantees cross-run byte identity: timed integer work can stop anywhere.
For every short case after the first three arms, execute old/early two more times each,
with reverse AB/BA order (initial first order also rotated). Thus 206 executables total.
Report r0 for everyone and separate 3-run medians on short plus the raw scores, walls,
CPU, hashes and iterations. Never drop short/no-fraction cases. No rerun replacement.

Gate (all required, every cost integer, smaller is better):
1. All 206 runs, all three outputs chosen per run, valid and official + independent
agree, all own finish <= own unchanged Best <= own integer. Every no-fraction
run has byte-identical same-run outputs and zero DP; all five data cohorts have
their declared sizes; no timeout or external wall >2.55s. Use CPU6 under shared flock.
2. r0 own paired effect overall >=0.5% lower than own unchanged Best, >=10 wins,
natural >=0.2% lower and >=6 wins, and both improvements remain after removing one
largest saving. Old and shadow are separately compared next; paired is not a substitute.
3. Against each of r0 external full-deadline strong old and external shadow:
overall >=0.5% lower, >=10 wins; natural >=0.2% lower, >=6 wins; highD total
nonworse and ≥1 win; overall and natural still better excluding one biggest gain;
every r0 case (including short) may cost at most 3% more. Short r0 combined
may cost at most 0.2% more against either control. Independently, across short
repeat medians, early may cost at most 0.2% more than old; every short median
at most 3% worse. Median criterion never replaces or relaxes the first-run gate.
4. Report diagnostics by absolute cost, time and mechanisms only. Pass means
eligibility for a separately authorized exact official comparison, not adoption,
not a claim this passed final judge or rank changed. A failure leaves 116-equivalent unchanged.
