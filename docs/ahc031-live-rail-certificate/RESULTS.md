# AHC031 same-deadline one-day rail repair (development gate failed)

The [previous original 2,000 score and 102nd equivalent](../ahc031-flexible-rails/README.md) remain protected: 303,774,444 total absolute cost / 460,317,859,562 common relative points. Neither historical data nor opponent solutions were opened. The goal was to preserve the [previous fixed-work, exact shortage certificate](../ahc031-fixed-rail-certificate/README.md) without adding wall-clock budget. The initial short-open-wedge result and the later timing result answer different questions.

## Setup and outcome

Fresh original-generator inputs, before scoring: ordinary 6, near-full 3, dense 3, and saturated 2; exactly nine passed the predeclared active threshold `31*N < min_daily_slack <= 20,000`. Compared in one executable, common CPU affinity and alternating order: original 2,380ms; old 2,425ms (+45ms, **extra budget**); candidate replacing the last 45ms of the old rail stage at 2,380ms; and same-schedule calculation shadow emitting the prepatch plan. A tested patch only changes one day per selected parity and lowers its area shortage. This is the first small **development** wall-clock comparison, not fixed-work or holdout.

All **56** outputs tile the board and agree exactly with official Rust and independent Python; maximum elapsed wall time **2.437813s**, within the preregistered 2.60s pilot budget (contest limit 3s). Measured from process launch to exit; official replay is not in the execution time. The official absolute objective is minimized.

| 14 case split | Original 2380 | Extra old 2425 | Candidate 2380 | Calculation shadow 2380 |
|--|--:|--:|--:|--:|
| Normal 6 | 1,246,058 | 1,239,517 | 1,311,309 | 1,344,888 |
| Tight 3 | 2,959,087 | 3,077,558 | 2,853,243 | 3,040,117 |
| Dense 3 | 633,560 | 628,880 | 637,054 | 643,745 |
| Saturated control 2 | 5,068,227 | 5,068,227 | 5,068,227 | 5,068,227 |
| Total | 9,906,932 | 10,014,182 | 9,869,833 | 10,096,977 |

The candidate indeed won **four deterministic within-run certificates** (11 changed days, total 124,096 absolute cost reduction relative to its own emitted-before-patch plan). The strongest came from the tightly packed cases. The internal repair stopwatch differs from the end-to-end process stopwatch; the candidate's instrumented maximum repair time was just **13.637ms wall**, including its diagnostics on the repair path. Early exits without any shortage are recorded as zero repair time; that statistic is not a total-budget measurement. No accepted local patch increased that day’s shortage.

Active 9 sum 4,519,884. Versus the ordinary 2380's 4,557,987 (-0.84%, 3W/6L), the total deterioration after removing the best case is **+76,249**. Versus the stronger-extra-duration experiment (4,675,226), removing the best case gives **+40,763** deterioration and there are only two wins. Versus the shadow (4,751,732) the candidate is better by 231,848 and remains ahead by 100,124 after dropping the best gain, but that alone cannot pass. All nine active case prefixes differ between the two timed processes, so the cross-arm comparison is not a matched-prefix claim; the recorded within-arm certificate is the proven quantity.

The normal arm is **5.24% worse** in total against full original 2380, with a single dimensionally small-margin normal input 293,638→343,985 (**17.15%** worse; no candidate repair existed in that run). Its area cost was zero in the arm 2 preplan and final, so this is timing/reallocation and wall choice, not an illegal patch. Against original the normal cluster decreases area penalty 15,600→8,800 but shifts horizontal wall cost 516,107→872,975 and vertical 714,345→429,528, for negative balance. The dense group also violates a 0.5% check against both old controls. The added 45ms old is not itself a monotone guarantee because changing a total deadline changes timed phase execution. These outcomes fail the explicit natural/maximum/minimum win safeguards; **do not adopt, rerun genuine 2,000, or choose test-specific gates**.

## Next distinct direction

The [phase decomposition and post-stock fixed add-on](PHASE_DIAGNOSIS.md) preserve both the no-patch normal regression and the repair remaining after a stock run has completed.

The structural idea is real as a short **optional** repair, not an unconditional 45ms reservation at this early feature gate. An opportunity-driven follow-up may keep the original deadlines and only use naturally remaining time once a completed old path has observable area debt. Alternatively compare full old 2,425ms against old 2,380ms **unmodified** plus up to 45ms certified repair and shadow, both under a 2,425ms cap. Do not calibrate a density or move count to these same fourteen outputs. A control that finds no real spare time ends this route instead of paying more of the existing search budget. No change in protected rank.

## Reproduce or audit

Work at this directory with the [official tools](https://atcoder.jp/contests/ahc031/tasks/ahc031_a) built as in the sibling study. The public sources and tooling here make no external submit. The checked-in candidate is GNU C++23 standalone; numeric arm 0–3 is for diagnostics, no-argument is arm 2 (not a release). The original bytes, patch, generated full source, seeds and independent replay are reproducible in this commit together with the two sibling studies.

```bash
sha256sum -c FROZEN_SHA256SUMS
python3 src/gen_cases.py run/cases /path/to/official/gen > run/regenerated.csv
cmp run/manifests.csv run/regenerated.csv
g++ -std=c++23 build/candidate.cpp -o build/solver
# One core under an exclusive benchmark lock; the original process times can vary.
python3 src/run_pilot.py . /path/to/official/vis ../ahc031-joint-rail-wedge/src
python3 src/judge_gate.py run/pilot-output/stats.csv
```

[Per-arm official/independent ledger](results/stats.csv), [verbatim gate](results/gate.txt), [56 outputs and certificates](results/outputs-and-stderr.tar.gz). The act of running a timed solver again does not guarantee reproduction of the saved coordinates; audit its supplied outputs directly if reproducing the recorded result rather than running a new pilot.
