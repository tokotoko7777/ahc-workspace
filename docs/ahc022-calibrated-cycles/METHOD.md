# AHC022 long-cycle and placement-risk handoff

2026-12-17. These are separate research directions, not changes to the protected 184-place equivalent.

## Reproduce offline
Use Python with NumPy 2.3.5 and SciPy 1.17.0. Limit OpenBLAS/OMP to one thread. Four synthetic only scripts:
- python3 -B cycle_mass_ref.py
- python3 -B stop_synthetic22.py
- python3 -B posterior_surrogates22.py
- python3 -B retained_mass_ref22.py

For the public board-only comparisons, cwd disjoint-risks-dev-v1, with manifest SHA c51b7d7a27d12c58f844e95cbc2b0aa9abb6e7854462d6dbeda9c26ac8e3bf6d and seed SHA fe706615ecef9f26e6de1db902132b1847fdd1c017365e66c9c58f6dedc735da:
- python3 -B PATH/layout_risk22.py --public public --arm old=board-0 --arm repair=board-1 --arm uniform=board-2
- python3 -B PATH/layout_edits22.py
- python3 -B PATH/warm_block22.py

No script above reads tester hidden inputs, current holdout, or system cases. File names of the four C++ fragments are descriptive: mass/retention are diagnostic-only; append post_tail22.inc within dipole22 before choose, hook immediately after its original acceptance check, then opt in with AHC022_POST_TAIL. Parent owns actual official verification/Git.

## Mathematical distinction and guard
Normalize every listed permutation to the same MAP, with matched diagonal 1 and off-diagonal weights W. For a true posterior whose weights are products along a permutation, Z_t=perm(I+tW). If a nonnegative Schur elimination confirms positive pivots, rho(W)<1 and log det(I-W)^-1 is a sum over closed walks. For every distinct known directed simple cycle c, its pure repeats contribute -log(1-w_c). Closed walks that follow different simple cycles do not overlap after canonicalization by rotation. Z ignores repeats of that c and is upper bounded by the product over distinct cycles (1+w_c). Subtract the pure repetition series for known c, restore log(1+w_c), obtaining Z<=det(I-W)^-1 prod_c(1-w_c^2). Consequently the retained posterior mass is at least Z_K^lo det^lo / prod_c(1-w_c^2)^hi. Triangular inclusive rounding applies to the supplied W, not to calibration of the temperature likelihood model. Every listed permutation and each directed cycle must be deduplicated. W must use a common MAP normalization; w_c<1 follows from contraction. Invalid pivot or unknown normalization means no certificate, not automatic continued querying. Low retained true mass should disable a top-K arm.

Synthetic examples: uniform 7! gives exact top64 mass 64/5040, no spectral certificate. Pure four-cycle with edge weights .5 gives mass of top2 exactly 1, elementary bound 255/256, corrected bound 1. On 96 small generated models, all one-sided certificates were below the independently enumerated truth; at 90 percent, ordinary det certified 7 and known-cycle-corrected detained 72. All 24 diffuse cases abstained, with top64 true median 20.69 percent; selecting a question from truncated posterior is then not warranted.

## Empirical status
Fixed public layouts: 42,021 pairs, 1,394 close. Pooled distance can improve while best single probe worsens (3,112 total / 309 close). Equal support and nonincreasing E: up to 4 steps to optimize twelve largest remaining probe-fee estimates improved those proxy tails, whereas pool proxy optimization did not. Parent's new official development 48/48 passed legality/audit but the recovery-fee variant did not pass head-to-head score or measurement-cost gates; do not promote. The post-warm block on fixed public layouts hit 41.9 percent more pair affinity proxy yet changed 28,260->28,254 synthetic mistakes, with high S worse. Do not promote. Small synthetic complete posterior supports multiple alternatives only where concentrated: many-cycle rings benefit, diffuse states do not, and a more accurate posterior alone cannot fix a bad acquisition proxy. Nothing here opens official final inputs or justifies changing rank.
