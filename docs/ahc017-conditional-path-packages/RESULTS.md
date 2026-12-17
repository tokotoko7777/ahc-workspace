# AHC017 two-edge reopened paths as a source of equal-size day bundles

**Fixed exploratory result, not adopted**. Protected 14th-equivalent 1,852,697,050,188 on the genuine 2,000 (leader bowwowforeach 1,993,227,663,417) was not edited. Neither authentic inputs nor any AtCoder submission or other participant's implementation were accessed. [Official problem](https://atcoder.jp/contests/ahc017/tasks/ahc017_a). This follows the [geographic permutation and layered distance diagnostic](../ahc017-regional-bundle-and-detour-width/). Its six recent generated development inputs and original outputs are intentionally reused for a methods diagnostic, not as independent acceptance data.

## Distinct route witness on the partially closed graph

For each sampled source, day and target, compare shortest length with ≤1 allowed closure to length with 2 allowed closures, using the exact layered graph. If the latter is strictly shorter, walk the actual parent path: it uses two distinct marked closed roads, and its explicit edge lengths match the exact computed distance. Accumulate that marginal gain by the pair used, not by the sequence in the completely open graph. The control receives the **same source-target receipts and amount of weight**, but groups their two closures along the ordinary fully open shortest path if precisely two such closures are present. No hidden input is involved; all graph topology and incumbent closures are available. Each step is only an optimistic route opportunity; it does not yet account for other routes or where to conduct this work.

| Fixed samples | Source-target opportunities | Weighted exact second-road marginal | Different from base shortest-path pair |
|--|--:|--:|--:|
| Natural 4 | 47,261 | 48,565,162,511 | 29,766,840,832 (61.29%) |
| Capacity-tight 2 | 25,766 | 20,058,279,581 | 12,927,784,833 (64.45%) |

These are exact weighted counters on eight sampled geography roots, not official whole-instance gains. The natural and tight distinct-margin percentages justify that the constructed witnesses differ substantively from existing fully-open path baskets.

## Equal opportunity at assignment; false positive in sampled score

In both arms select the same four original days, chosen by larger marginal promise among those with proposed bundles in both arms. Each day contributes exactly its highest-weight two-edge package from that arm. Reuse the same four-day matrix optimization, but label all pairwise cells with eight-root distances to avoid expensive repeated exact scoring. The first day alternative refuses disconnected graphs; moving equal two-edge packages preserves every day's count, and a permutation preserves every edge's single task. No chronological condition, no larger relocation width for the new arm. Compare resulting exact score with official Rust and independent full source-target evaluation; byte-identical results reuse the already verified same-input output.

| Original measure | No change | Fully open path package | Partially closed path package |
|--|--:|--:|--:|
| Natural 4 absolute | 36,556,316 | 36,561,134 | 36,576,441 |
| Near-capacity 2 absolute | 23,126,577 | 23,256,724 | 23,126,577 |

All 12 outputs remain legal, fully connected, and official/independent agreement. In natural 0000 the partial witness selects the exchange that lowers the sampled sum by 515,490,930 (a different scale from official rounded points), but **true** full-graph inconvenience gets worse, 6,651,605→6,671,730 (+20,125, +0.303%). The nearest other arms do not rescue it; the fully-open control itself gets +4,818 worse there, and +130,147 worse in the larger near-capacity input. No new method achieves a true improvement. The all-pairs scores of **selected** schedules firmly show the reversal; the full all-pairs matrix of unselected alternatives was not measured. Never alter the time-limited retained program based on this evidence. No same-time/holdout or genuine 2,000 rerun.

For future work, use the per-pair reopen-budget decomposition as a diagnosis, not a direct reward. Valuing whole closed-path promises with a held small root sample does not account for broadly harmful receiving-day interactions. A distinct big approach is to preserve multiple short alternatives during initial construction, instead of charging the selected pairs' multiday relocation after the fact. Do not add more post-hoc width or optimize on these six inputs.

## Reproduce

Build official gen and vis into build/gen, build/vis. GNU C++23 source includes its own O3. The primary test captures a solution with normal budget once; for identical numbers use archived base outputs and matching rows instead.

```bash
mkdir -p build run
g++ -std=c++23 src/protected.cpp -o build/protected
g++ -std=c++23 src/score_fast.cpp -o build/score
g++ -std=c++23 src/route-package.cpp -o build/route-package
python3 src/fresh.py run/bundle-natural --count 4
python3 src/fresh.py run/bundle-tight --tight --count 2
for c in bundle-natural bundle-tight; do
  python3 src/capture.py "run/$c" "run/$c-capture"
  python3 src/measure_packages.py "run/$c" "run/$c-capture" "run/$c-packages"
done
```
