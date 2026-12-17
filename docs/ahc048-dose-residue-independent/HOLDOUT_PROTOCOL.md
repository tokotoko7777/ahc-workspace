# AHC048 independent gate (unopened results at freeze)

Candidate/source remains SHA-256 `0cc059d5ad6eea7b74817588c820f529579260f238da452268449fa34fa67dfb`. No candidate, coefficient, budget, or selection change after development. Same binary's old, shadow and residue arms, total 2,400ms. Unlike development, these 48 inputs have not been scored by any arm. Analyze all of them, including those without a feasible fractional plan and those where strong integer wins.

- Natural: first 36 untouched official-gen default inputs in hashed seed order.
- High material price / fractional stress: first 3 K12/T64000/D2400 and first 3 K20/T56000/D3500, reported together and by stratum.
- Short / no fractional stress: first 3 K6/T4000/D1500 and first 3 K14/T12000/D1800.
- Exclude formal 2,000, public seeds 0–4999, all recorded pre-existing development/held-out streams in `prior`, and every existing experimental seed manifest (including a reserved-but-unrun stream); check input SHA-256 and official-generator metadata. Seeds are fixed before running. No original official test data are opened or ranked in this run.

CPU6; exclusive shared lock; same randomized-by-index balanced rotate/reverse order as development. Rust official score and independent bit-replay on every file; upper wall 2.55 seconds, fixed 3-second official limit and T operations. CPU as well as wall, tube charges, absolute error, no-op/active counts, paired per-case raw scores and largest changes.

All gates required, separately against strong old and shadow: >0.5% reduction over all 48, at least 8 strict improvements, and positive improvement after removing the largest gain. Natural 36 at least 0.3% better and positive after removing the largest natural gain. Each combined stress layer no more than 0.2% worse, no case >3% worse vs either, all legal and wall <=2.55. No favorable reseeding or retesting an arm that fails. This only validates a candidate for discussion of official testing; no official 2,000-case execution until parent approves.
