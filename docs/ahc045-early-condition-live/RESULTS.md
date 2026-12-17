# AHC045 initial conditional ordinal fit: live development (not promoted)

Keep the official 62nd-equivalent incumbent, **2,390,046,175,386** over the original 3,000 (query-flow). This experiment never opened the original 3,000 or the separate narrow-L supplemental cases. Only the new initial learning hook is candidate; questions, query amount limits, grouping routines and later solver phases are unchanged as code. Group and late-query outcomes can vary with the changed model or the existing clock cutoffs.

Exclusive CPU8, 2026-12-17 14:48:29–14:50:41 JST (share rechecked free 14:50:44), sequential five-arm alternating order, 20 new official inputs, **100/100 legal and exact official/independent**. Each test returns a true road length; smaller is better. SHA256 candidate source 78654a394b8a1cfcff1d1b49adc9a44b64a0b1aafef893a7b96c92cf6a5b26c3, executable 624b9b947af6ac89db00fc84ca246450524eff75497aff008baa4e68a7b23c09; both and the prospective gate checked before first invocation.

| New cases | Stock / long gradient / uniform / bounded candidate / compute-and-discard shadow | Arm3 versus stock | Arm3 worst versus shadow |
|--|--|--:|--:|
| Natural 12 (9 active) | 2,428,404 / 2,412,505 / 2,403,158 / 2,457,268 / 2,405,141 | +1.1886% | +25.5241% |
| M85 L8 W2250 ×4 | 965,430 / 971,414 / 971,839 / 970,909 / 962,676 | +0.5675% | +3.6660% |
| M14 L9 W2450 ×4 | 1,054,160 / 1,054,937 / 1,052,538 / 1,046,216 / 1,058,321 | −0.7536% | +0.9132% |

**The bounded candidate used no actual conditioned draws in any of 17 active cases**. This is a workload/integration failure; it is not a live quality test of the conditioned model. The uniform control applied once. Apparent giant gains are clock-dependent after fallback, not usable improvements. Natural maximum +24.2574% against stock is natural 0008, where the bounded hook did **zero** conditional particles and kept the same number (7) of stock particles as direct stock; the 78 ms stock cutoff can still leave different final partial iterate counts and later search trajectories. This difference cannot be causally attributed to conditioning or candidate extra stage work in that case. All 5 used identical initial 240 questions and total 400; planned grouping changed across all 5 and must not be interpreted as meaningful relative score. The shadow took ordinary unchanged output from the calibrated old model if it could run the kernel; aggregate differences include clock perturbation. One strong-long giant control's early questions were a strict clock-truncated prefix (43); no bounded prefix changes. Read complete per-case results including all counts, WTL, largest case excluded, and worst case in results/summary.json and results/live.csv.

Max arm3 wall 1.665545s; max all 1.684817s. Both natural and M85 fail the relative gates; the completion test is 0/17 rather than ≥90%. The prespecified natural largest-gain-excluded advantage is negative vs every control; the largest natural loss is not evidence about the infeasible all-particle path. **No independent gate, no official replay, no scope fiddling on these development cases.**

Next: remove the exclusive all-eight condition and replace, rather than append, some fit work. Keep a legal stock component regardless of interruption; after completing a bounded atom mix only that verified particle, or pre-pick a small public subset of ordinal edge constraints and guarantee across-the-board moves. Test fixed-work quality and wall feasibility separately on new generated cases. Use a compute-only shadow with identical pending work and preserve the old timings for the natural controls before any larger holdout. Do not repeat this large appended batch.

## Reproduce

Use official gen/tester linked from https://atcoder.jp/contests/ahc045/tasks/ahc045_a , under build/gen and build/tester. No additional flags needed for the ordinary source except GNU C++23; the development macro emits timings from stderr.

```bash
mkdir -p build run
g++ -std=c++23 -DEARLY_CONDITION_AUDIT src/early-condition-live.cpp -o build/early-condition-live-v5
python3 src/fresh.py earlyLive-natural 12
python3 src/fresh.py earlyLive-medium 4 --M 85 --L 8 --W 2250
python3 src/fresh.py earlyLive-large 4 --M 14 --L 9 --W 2450
taskset -c 8 python3 src/live_early.py run/early-live-d20 run/earlyLive-natural run/earlyLive-medium run/earlyLive-large --bin early-condition-live-v5 --arms 0,1,2,3,4
python3 src/summarize_live.py run/early-live-d20/live.csv
```

Respect the shared exclusive benchmark lock if other experiments are running. Results will not be byte-identical on every machine because the retained solver and early budgets propagate wall-clock cutoffs. The archived 100 outputs and corresponding judge logs are from this particular run, without source coordinates; regenerate the exact new inputs from the seed manifests. These are not contest submissions.
