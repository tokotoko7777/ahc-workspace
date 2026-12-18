# Independent-from-first-factorial repeat on previously used AHC045 inputs

Freeze the first winning experimental combination at SHA256
78e8bb99499886a2e1de8fb4f74c53195757a8f6de4e6c71e1881cc4965f2813; no change.
Compare protected 6-particle baseline twice, pure 32 particles, and a same
32-particle shadow applying only the old grouping but computing contender DP
under the same physical time. New optimizer/guards/features are *not* added.
The population is previously scored by a prior research branch. Join that
branch's CSV, raw official logs + stdout, signed input manifests and the
official tool output only for those old cases. Never test an archive case on
the strength of a manifest alone. Exclude 37 recent opened cases, both
official seed sets known here, and any duplicate raw or canonical fixture
(relative ordering of G does not matter; geometric duplicate audit is
conservatively permutation/reflection invariant, not a tie-key proof).
Population preset, not dependent on outcomes from the candidate:
* include every prior measured low-L (3–6) natural case after exclusions;
* select two prior measured natural L>6 cases in each cell (L7–10/L11–15 ×
  M1–49/50–149/150–399), first by published split/file before measuring;
* add two previously scored unused-in-this-session cases from each of b_giant,
  b_small, v2_dense, v2_thin, v3_thin, v4_large, v4_short by lowest file number.
Aggregate reports retain true natural versus stress categories and a
low-L-large subset (>=60% of roads have group size >L). Base/A-A differences
are noise, not improvement. All arms share 1710ms, CPU6 + same lock case by
case, official + independent exact verification, same full input.
Repeat gate for requesting an unopened experiment (not for merging): joint
must be >0.6% shorter than strong and matched shadow in low-L-large and the
full measured natural cohort, >0 after excluding largest paired gain, >=half
wins, worst loss <=4%, no illegal output, wall <1.9s, and at least 100 ms
internal output margin. No inference from this previously encountered cohort
alone about the unobserved population or formal rank.
