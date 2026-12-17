# AHC017 geographic bundles across days and decomposition by reopened-edge budget

Keep the formal protected 14th-equivalent **1,852,697,050,188** over the genuine 2,000, leader bowwowforeach 1,993,227,663,417, difference 140,530,613,229. Protected C++ SHA256 1f432a4ea38f93610c7210821cf3c3fb48b8e8b4213122a73db5bde7d86541d6. See the retained [formal result](../ahc017-monotone-closure-construction/FORMAL_RESULT.md) and [official problem & tools](https://atcoder.jp/contests/ahc017/tasks/ahc017_a). This stage accessed only fresh development-generator inputs, not the authentic 2,000 or older holdouts. No elapsed-time adoption comparison.

## Four-day permutation of whole spatial bundles (not adopted)

Days are exchangeable; adjacent day labels have no mathematical significance. Fix a geographic interval in projection of road midpoints (x, y, x+y, x−y). Keep all work outside that interval as it was. Inside, each selected original day contributes one whole bundle. For each receiving day d and origin j, directly score all pairs in graph with outside work of d closed and the inside bundle of j closed. If combined count exceeds K or that residual graph is disconnected, its matrix entry is forbidden. The cost for a chosen permutation is exactly the sum of its row entries and the unchanged days: each old edge appears in exactly one bundle or in the unchanged outside. Across the four selected days, compare best single transposition, repeated locally improving transpositions, and exact enumeration from the **same** full matrix. In a distinct control the same set of permutations is evaluated using eight spatially weighted source observations (farthest first, Voronoi weights).

1,200 generic exact finite/forbidden matrix checks against independent nested loops, including a planted 3-cycle with no improving 2-swap. For four new normal and two public near-full-capacity inputs, there are 24 such matrices (the four selected workdays prioritized the largest old all-point contributions among nonempty, with at least three interior edges). Out of 288 off-diagonal entries, 47 are over daily capacity; 241 computed, 8 disconnected. **No strict gain in any matrix or any arm.** All 24 candidate schedules and six original schedules are valid, every day connected, independent all-pairs scoring and official Rust agree exactly. Whole natural/tight absolute disadvantages remain 36,556,316 and 23,126,577 respectively. Absence of gain in this fixed 34%-interval / four-day test does not imply an arbitrary regional exchange has no gain.

## Which detours need more than one road?

For a known day and sampled source, use ordinary Dijkstra on a layered graph: continue at the same layer across an open road; increment the layer on every crossed road currently closed that day. Then prefix-min within each vertex's layers obtains the exact shortest path with no more than k allowed closed roads, for k=0..3. Positive weights ensure repeating a road is not advantageous. This per-pair diagnostic does not reopen a single common road across all pairs and does not account for reassigning the repair job to another day; it is an optimistic bound and not a feasible work plan. A 420-example independent subset enumeration with Floyd-Warshall matches all **58,820** source/target/budget distances.

| Weighted diagnostic, 8 public geometry roots | Recoverable with one road | Extra for two | Extra for three | Still remaining |
|--|--:|--:|--:|--:|
| Natural 4 | 44.4647% | 20.7005% | 11.3212% | 23.5136% |
| Tight 2 | 41.1036% | 20.4475% | 13.5126% | 24.9362% |

On every one of the six inputs, allowing the best single closed road for each pair separately leaves more than half the weighted inconvenience. This is not a decomposition of the difference to the historical winner; the winner and former leaderboard cases were not used. This motivates asking which near-optimal path actually emerges under two allowances, rather than collecting edges from a base path that assumes the entire graph open. This direction is separate from exchanging a large region and from the previous all-open path baskets.

## Reproduce fixed measurements

Use the original official gen/vis binaries from the official problem archive as build/gen and build/vis. Other programs below each compile GNU C++23 without optimization flags; O3 is in the source.

```bash
mkdir -p build run
g++ -std=c++23 src/protected.cpp -o build/protected
g++ -std=c++23 src/score_fast.cpp -o build/score
g++ -std=c++23 tests/regional-permutation.cpp -o build/permutation-unit
g++ -std=c++23 tests/reopen-width.cpp -o build/reopen-test
g++ -std=c++23 src/region-bundle.cpp -o build/region-bundle
g++ -std=c++23 src/reopen-width.cpp -o build/reopen-width
./build/permutation-unit
./build/reopen-test
python3 src/fresh.py run/bundle-natural --count 4
python3 src/fresh.py run/bundle-tight --tight --count 2
for name in bundle-natural bundle-tight; do
  python3 src/capture.py "run/$name" "run/$name-capture"
  python3 src/measure_bundle.py "run/$name" "run/$name-capture" "run/$name-matrices"
  python3 src/measure_reopen.py "run/$name" "run/$name-capture" "run/$name-reopen.csv"
done
```

For exact reproducibility of captured old schedules, after regenerating inputs place the results/bundle-*-frozen outputs and corresponding capture CSV in each run/bundle-*-capture directory; skip live incumbent re-capture, which uses normal wall-clock stops.
