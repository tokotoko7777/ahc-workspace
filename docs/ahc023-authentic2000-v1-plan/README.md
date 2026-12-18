# AHC023 V1: prospective authentic 2,000 case plan

**Plan only. Original seed bytes, input files and own/other output
tapes have not been opened or generated for this plan. Do not run
until frozen V1 passes all of the one-use, 64-case prospective gate
and the root separately approves this exact plan's protected input
access.** No official submission, no model tuning using the 2,000,
no collecting participant submissions or editorials.

## Exact source and comparator

- Official [rules and scoring](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a):
  2 seconds, 1,024 MiB, 100 months, 20×20; an OK case yields the
  integer 25 × the sum of D−S+1 from planted/harvested crops,
  with erroneous cases counting zero. Historical position is after
  the system test across the 2,000 cases with 500 each at d=1..4.
  The [official seeds](https://img.atcoder.jp/ahc023/seeds.txt) must
  hash to 0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32.
- Official [rating-result JSON](https://atcoder.jp/contests/ahc023/results/json)
  directly read and pinned; its actual first row by place is
  Place=1 / sugim48. The [official raw scores](https://img.atcoder.jp/ahc_standings/ahc023/result.csv)
  are only numeric score metadata, not any submission body. Sum
  max(0, case points) of all 2,000 for each row. Top three must be
  1,782,120,500; 1,776,729,900; 1,776,406,550, matching
  the official results order (sugim48, hogloid, saharan). Score
  position is comparable against these frozen published scores.
  A tie with first is "tie", not "beat"; no new live rank/submission.
- The immutable own [rank-52-equivalent reference](https://github.com/tokotoko7777/ahc-workspace/blob/ac1b9ad465781bc8bd80f371c72230a2906aba0b/docs/ahc023-phase-witness-exchange/README.md)
  is certified 2,000 legal, 1,614,347,600 total, old host maximum
  1.766427 s. Source identity and actual score rules:
  [official evidence](https://github.com/tokotoko7777/ahc-workspace/blob/ac1b9ad465781bc8bd80f371c72230a2906aba0b/docs/ahc023-phase-witness-exchange/OFFICIAL_EVIDENCE.md)
  and [old freeze](https://github.com/tokotoko7777/ahc-workspace/blob/ac1b9ad465781bc8bd80f371c72230a2906aba0b/docs/ahc023-phase-witness-exchange/CANDIDATE_FREEZE.txt).
  The 13 old per-case score/time/hash metadata Git blob IDs
  and column headings are pinned in PRIOR_GIT_BLOBS.json. Do not
  load or re-run the protected historical tapes; validate unchanged
  score metadata and regenerated input identity. Old timing is on
  a different host; this is a same-input/scoring score comparison,
  **not a same-machine speedup claim**.
- Candidate is frozen V1 source and binary already used in the
  prospective gate, not any later candidate or source variant.
  GNU C++23, source O3 pragma, no extra compiler options. Native
  Rust gen/vis with verified official tools archive and Cargo.lock,
  plus separate Python tape verifier. All code SHA pins, CPU and lock:
  [PLAN_PINS.json](PLAN_PINS.json).

## After separate approval only

1. Verify all source/tool and metadata pins. Verify the archived
   metadata uses all 2,000 unique file and seed IDs in official
   seed file order and the archive's raw hashes, 500 in each d,
   rank1 source row and integer absolute total, old comparator
   sum and old max runtime. Check fresh64 disjoint numeric IDs.
   Regenerate official cases only from the pinned published seed file
   using the pinned original Rust gen; no replacements, reordering or
   selected subset. Reject the plan if any raw hash, crop-duration
   sum, board dimension or published metadata mismatches.
2. Only the single v1 candidate runs on the prepared inputs. Use CPU8
   and the same shared lock device/inode, acquired and released for
   each case; competitors' scores and raw body cannot influence its
   options. The native CLI and independent replay must match the
   integer score, enforce every scheduled crop's real planting and
   harvesting, and check legality, wall, CPU and RSS.
   Archive one outcome row per case with hashes, run date, clocks
   and no adaptive replacement or solver substitution.
3. Resume with the same pins and no repeated committed case. A
   fully observed successful invocation's output/timing receipt
   may be re-validated, but the solver will not run on that case
   again. Failed timeout/legality/memory/mismatched solver metric
   or ambiguous interruption stops re-execution of that case:
   preserve it and ask root to assess. Before any solve, verified
   transient I/O failure can be repaired under the same inputs/code.
   Lock handover, next index and explicit rows saved atomically at
   each case. Stop registering new cases after 17:55 JST and preserve
   partial state; publish no 2,000 aggregate or position while partial.
4. For a completed legal result, compute native and independent
   totals, W/T/L against the 2,000 same input frozen old rows, d
   subgroups, worst points, local maximum and median time. Position
   only against the official score table, in integers. Highest score
   strictly greater than official first is required for "first beaten."
   Preserve pins/commands, per-case score/time/hash metadata, and
   aggregate in Git on the research branch. Parent alone writes Git.

## Time estimate and contention

The one candidate nominal solver time is 2,000 × 1.7 s = 56m40s
of lock-exclusive wall. Independent replay, native visualizer,
generator, lock handover and checkpointing give roughly 60–65 min
of exclusive-equivalent work; overlap CPU estimates from the archived
same-host controls are recorded separately. Rerunning the archived old
comparator would double solver lock occupancy without changing the
comparison population; not planned. With other timed lanes at steady
1/3 lock share, about 3–3.5 hours elapsed or longer during active
cohort backlog. Monitor complete case count, lock wait, and projection
at 100 sign-offs (no tuning from scores), and finish or stop before
18:10 JST with the 17:55 measurement cutoff and archive slack.
