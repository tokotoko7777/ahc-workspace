# AHC048: exact 2,000-case render-only comparison

Prerequisite: the frozen isolated independent 48-case gate passed all criteria.
Candidate source sha256 30240bbb08672330d56015de5482fa8b834fe82019cf8e0672ff27024d113756;
binary sha256 6aff70d732a749a9250ae26b55e0c9ac2bdaf851417cf9897997f71b5591145f. Run
the exact binary in explicit `render` CLI mode without per-case diagnostic side plan
serialization. Do not change source, parameters, initial recipe, or mode after seeing
an official case, run one invocation per case, and do not cut the 2,000 run based
on an outcome. No other solver arms, new q, coarse branch, DP, or higher resolution.
The protected archived comparator is the official portfolio (Git 764f372353bea98153b866ebebd608f6a5b07c4f,
source SHA 39f4e748c15a9e8f86a084b525cd4201bac5de649d437302e96c11fdb9963dd0).

Preflight replays format and hashes of official seeds, case order, metadata and full
raw score matrix and original rating-results snapshot. Regenerate all 2,000, check
the ordered-input digest and each input SHA against the 20 pinned older Git CSVs.
Reproduce original winner montplusa 1,129,730,769,846 and absolute / relative old
360,100,994 / 234,169,781,763 with archived minima. Verify relative scoring with
two integer round-half-up formulas, excluding invalid nonpositive values from the
minimum calculation and awarding zero. Compare old and new under one set of per-case
minima including both and the 1,205 historical rows, re-evaluate all historical
scores if a case minimum changes, and report the leader/gap + archive rank-equivalent.
AtCoder results JSON contains 3,496 records without scores; matrix has 1,205 score
rows. Cross-check all available named top placements; use "rank equivalent," no
assumption that an unmatched name means a new participant. No submission.

First isolate single solver (CPU6, exclusive benchmark lock) on 9 fresh official-gen
cases: natural4; high K20/T64000/D4000 x3; and short K17/T9000/D900 x2. No case used
to change the frozen program. Require legal, exact local official and independent
match, <3s for every probe. Keep this row set and time independent of the formal
parallel profiles. Next one process per logical CPU0..6 for official 2,000 under
the same shared exclusion lock, with exact source/binary and input manifest,
and official+independent validation on each. Parallel wall is a separate diagnostic,
not called an isolated TL measurement. Timeouts or invalid outputs are recorded
individually and do not end the suite; do not simply substitute re-runs into scores.
Resource estimates 12–15 minutes for seven cores, <0.4GiB increased storage.
