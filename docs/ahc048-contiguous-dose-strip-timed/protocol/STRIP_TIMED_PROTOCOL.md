# AHC048 contiguous strip: fresh matched-time development only

Five arms, one GNU C++23 binary. "old" original fraction+integer with 2.4s total,
"render" identical original fraction generator but redraw any completed plan with
a moving seam and compact lanes, "coarse" additionally completes conservative q3
first with old demand quota, in the same 255ms legacy cap if legacy is eligible.
"shadow" additionally computes exact-operation richer sparse(q5, higher feasible q)
but discards all of its newly calculated solutions; "rich" uses the higher-quality
of those and the shared-state unchanged legal incumbent. Extra computation spends
only actual time before integer, capped by both 180ms and absolute 430ms from start.
No added time reserve. If richer bank or traversal is cut off, an earlier separate
complete coarse candidate remains; unprocessed targets of a usable partial plan
are legal pure defaults. No residue DP in this solver. No use of contest inputs.

Official generator, previously untouched. Natural10, highD3 (K12/T64000/D2500 twice,
K20/T60000/D3500 once), short3 (K6/T4000/D1600 once, K17/T9000/D900 twice),
medium tight high-density4 (K20/T18000/D400 twice, K13/T22000/D700 twice).
Keep all 20, including no-fraction and short. CPU6 matched 2.4s with shared exclusive
lock, case-by-case rotated arm order; first run only. Record per-case score, mass,
operations, remaining T, old vs render per-plan counts, exact candidate completion
flags, wall/CPU, pre-adoption same-run selection and integer incumbent. Score actual,
same-run existing best, and integer independently plus official. Previous exact
fixed geometry is not being reevaluated by wall clock.

Required gates for considering a fresh independent validation, not official rank:
- 100 actual/same-run baseline/integer output triples legal and matching official,
  wall <=2.55s, all returned final <= same-run common <= integer, no-difference
  physical arms byte-identical within their own executions.
- Legacy recipe shape can never grow operations or pours when rendered moving;
  matched per-plan absolute cost difference exactly D times saved injected grams.
  The q3 complete construction succeeds in >=19/20 of each coarse/shadow/rich arm.
- Rich vs its own same-run common >=0.5% overall lower and >=4 wins, and largest
  saving removed still lower. Against external full-deadline old at least 1.0%
  lower and >=4 wins; against external equal-calculation shadow at least 0.5%
  lower and >=4 wins. Remove the largest saving separately vs each, still lower.
- i) natural no more than +0.25% against either external arm, ii) short no more
  than +0.5% against each, iii) medium tight no more than +0.5% against each,
  iv) highD total non-worse against each. Worst external relative regression
  <=3% in either comparison. Against the coarse arm separately, overall no more
  than +0.15% worse. Do not exclude or replace any run to pass.
- Report baseline/render/coarse/shadow/final costs and throughput by category.
  Diagnostic arms are retained regardless of pass. Any further gate uses fresh
  data; no official 2,000 inputs or rank updates here.
