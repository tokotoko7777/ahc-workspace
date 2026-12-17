# AHC072: full-eight empty-floor precheck before building branches

This validates a safety/cost screen, **not a new solution adoption**. The [initial tributaries pilot](../ahc072-initial-tributaries/README.md) failed and remains failed. The earlier 371st-equivalent genuine version is unchanged; no genuine inputs, relative-score calculation, or standings changes. No fresh or deadline-controlled benchmark here.

## Safety proof and scope

Suppose the selected job ends the two branches with a whole, pure, eight-slime load that must travel to its unchanged nest; all other towers are restored by the branch endpoints. Form the permissive prior picture by treating every chosen initial slime as already absent and freezing every unselected tower. Eight slimes cannot land at a cell with any frozen tower, **even a receiving nest** (capacity is tested before returning colors). On an empty floor the complete eight leaves k=0, so its full-load moves are one step at a time. Before reaching the one home nest it cannot lose mass by returning different colors, because the carried group is pure. So the final meeting floor must lie in the empty-floor connected component of the nest even when all the chosen starting cells are already vacated. One simple reverse BFS labels that component before generating any candidate branch. All impossible choices can be skipped without excluding a possible whole-eight arrival. For the specified restored, pure fixed endpoint this is the exact final-leg graph; it remains only a necessary, optimistic *precheck* of the whole two-branch construction, since a reachable merge doesn't prove either branch can reach it or fit its own intermediate loads.

Do not apply this to a lower load (which may borrow supports or land on occupied floor), a cargo that splits/unloads partway, or a context that may permanently rearrange unselected support towers. The fixed two deliveries are evaluated **first** and the best legal prefix is held independent of this screen whether it finds any remaining option or not. The iteration tape of merge positions and both branch orders is unchanged.

## Verified fixed-work equivalence

200 small randomized physical boards, **5,134** candidate floors: 825 exact reachable, 1,944 exact empty-component disconnected, 2,365 already occupied and capacity-impossible. Reached distances equal a separate fixed-packet exact oracle and produce valid whole-board literal paths. The guard is disabled for seven in all unit choices. In particular, a new legal guarded solution is never obtained by pretending that a stack returns before its landing capacity is checked.

Use the same previous 11 development cases strictly as an *equivalence/work* check; no fresh conclusions about performance. The baseline is the actual fixed split, then the old variable merge tape computed with and without the screen. Each candidate's **11/11 outputs are byte-identical** with and without pruning and equal to the existing retrospective fixed-two/variable safe portfolio. All **33** recorded answers (including 11 fixed-two states) clear the hall and exact-move counts agree with independent ordered replay and official Rust.

| Work over frozen 11 | Fixed two, shared | Unfiltered optional merge | Screened optional merge |
|--|--:|--:|--:|
| Prefix moves of output | 553 | 427 | 427 |
| Whole complete moves (shared simple suffix) | 21,508 | 21,382 | 21,382 |
| Candidate attempts | 264 | 264 | 240 |
| Legal candidates | 264 | 240 | 240 |
| Cut without beginning either branch | 0 | 0 | 24 |
| Packet route calls | 1,776 | 2,040 | 1,824 |
| Expanded states | 277,908 | 168,407 | 161,219 |
| Traversed candidate edges | 1,130,104 | 688,914 | 660,469 |
| Diagnostic process time inside arm, excluding screening | 64.805ms | 71.888ms | 64.408ms |

Screen process time totals 19µs, including the disabled cases' petty call overhead. All removed candidates belong to the previous dense 0002 fixed tape; both arms keep its 56-move fixed split. The unfiltered control wastes 216 path queries before discovering the exact same impossibility. These operation counts show a strict reduction in this particular workload and no lost output; reported CPU values are not an equal-deadline test. Another input mix can hit the screen less or more.

## Decision

Keep the screen as a research result. [Whole-output scale and preparation cost](COST_CONTEXT.md) show a 0.0561% move reduction in the retrospective portfolio's artificial complete outputs and about 1.28% extra work against the protected solver's nominal 1.45s if this producer and its preparation were added. There is no measured transfer to that competitive solver. Do not schedule a same-time trial based on these small fixed-window differences or reinterpret the reused 11 as new development data.

## Reproduce the frozen comparison

Build official AHC072 gen/vis as in [prior evidence](../ahc072-initial-tributaries/citations/OFFICIAL_EVIDENCE.md). Use the [sibling study](../ahc072-initial-tributaries/README.md)'s archived command outputs and original development manifests. In that sibling directory regenerate `run/fresh` with its generator script and compare its exact manifest; extract `results/outputs-and-traces.tar.gz` under its `run`, and copy its `results/portfolio-diagnosis.csv` to its `run/portfolio-diagnosis.csv` for exact SHA checks.

```bash
mkdir -p build run
g++ -std=c++23 tests/full-load.cpp -o build/screen-unit
./build/screen-unit
g++ -std=c++23 src/verify-fixed-single.cpp -o build/verify-fixed
# build/vis is the official Rust binary
python3 -B src/replay-existing.py ../ahc072-initial-tributaries .
```

[Same-output work ledger](results/fixed.csv), [synthetic oracle](results/unit.txt), and [actual replay inputs' resulting plans](results/outputs.tar.gz). This proof screen is reusable only under the stated immutable-background and full-packet conditions.
