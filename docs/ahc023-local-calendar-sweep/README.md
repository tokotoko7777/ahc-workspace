# AHC023: short calendar DP on three adjacent sites

**Not adopted.** Preserve the old [52nd-equivalent original run](OFFICIAL_EVIDENCE.md): original 2,000 sum **1,614,347,600**, against official first sugim48 **1,782,120,500**. Genuine and previously held data were not opened. No submission, external service, or participant material was used. The parent for development is the existing stronger graph-lazy arm (`src/reference_graph_lazy.cpp`, compiled prior binary SHA256 `2f9c792db421547780bb34c6986b7213f3b49cf68093894db8167479ac13e85a`). The experiment uses eight new official inputs, two per waterway d, and absolute scores; no rank is inferred from the eight.

## What is exact and different

Choose a three-site geometry and nine months; freeze work and crop occupations outside it, including inside-site crops that cross the interval boundary. Each accessible site can change both the stock type and the actual planting month, not just reorder crops with fixed intervals. A finite type set retains every removed original type and selects earliest, latest and largest-count extras per harvest month; capacities are counts of actual distinct IDs. All arms use the same full set for a shared geometry and window. Holding a site fixed reserves those original IDs and restores their operations and blockage.

Sweep time, storing for each modifiable site the currently growing class setting its future harvest. No historical usage must be carried once a class's scheduled D has passed: every instance of the same class shares D, and all planted instances of that class before D are simultaneously alive until the harvest. Stock can therefore be checked exactly from active classes plus current planting additions. Division into two phase tests matters: before planting in month d, all existing plants with harvest at d are still obstructions; when trying to harvest d, those due plants can be removed on arrival. An occupied crop's inclusive site interval still conflicts with any other planting at that site in that month. Fixed tasks stay reachable in both tests. Forest depth order for planting and incremental opening for harvest prove legal same-month orders. The phase lookup runs BFS on the real graph for each local obstruction mask, with all fixed and (for controls) held sites restored.

The fixed DP optimum is for its chosen local scope and supplied stock; it is not the full-season spatial-frontier DP, a list of already timed placements, all-same-day planting, independent lanes in a fixed tree, or multiple finished room templates with only a class allocation afterward. Actual route may change per phase. On unit tests, 130 small graphs / 910 scope optima match independent full crop placement and literal ordering of same-month operations (5,527 schedule leaves tested), including duplicates, early planting and held sites. Four synthetic examples strictly need the third site. One goes 4→8→10 crop-days; the witness is on a tree and shows joint timing/stock, not inherently a route switch. `results/unit.txt` contains it.

## Fixed measured costs

| Eight cases from identical captured graph-lazy parents | Official sum | Change vs old |
|--|--:|--:|
| Old outputs | 6,445,425 | — |
| Best single-site exact | 6,445,525 | +100 |
| Best two-site exact, same windows | 6,445,550 | +125 |
| Three-site joint exact, same windows | 6,445,550 | +125 |
| Stronger two-site, unused transitions spent on more windows | **6,445,750** | **+325** |

Three sites cannot beat the same-window best pair in any of the eight (all eight equal by score); it loses to longer pair work in four and ties four, aggregate **−200**. The joint outputs included three installed crop occurrences with no common spatial path between the two operation phases of that crop, but the strongest same-window pair already matched those real case scores; route-switch evidence is not a contribution attribution. All **40** scores and schedules including eight captured parents agree exactly with the official Rust checker and independent literal phase replay. No candidate advances to matched runtime or held verification.

Same 96 primary windows: 288 single / 288 paired / 96 joint complete; exact leaf transitions 9,354 / 62,734 / 194,778, retained states 5,023 / 20,057 / 45,901. The broad pair arm includes those 288 pair solves and 186 extra geometry-windows, 844 solved + 1 bounded interruption, and 160,840 transitions (less than the triad despite extra windows). It is a **stronger same-logical-budget ceiling control**, not matched wall time or exactly equal transitions. Extra real BFS and candidate windows are separately counted. Cumulative arm process CPU (without common geometry/BFS) was 4.617 / 10.482 / 19.460 / 29.448ms, respectively. The separately captured parent run was clock-limited; these fixed-work clocks are not used as a speed adoption claim.

## Why extra coordination did not transfer

Same 96 selected fixed windows: exact graph-legal joint gain in **4** scopes (maximum 2 crop-days). Keep stock, window, fixed site occupation and all candidate planting days identical but drop only reachability, as a diagnostic upper bound: **82** scopes then get positive gain and become strictly larger, with maximum up to 25 crop-days. All of these proxy optima completed; no invalid proxy plan was scored, written, or proposed for submission. Of the real boundary checks, 4,000/7,680 phase/mask pairs would already prevent some immovable external operation. This shows many apparently unoccupied local opportunities share a corridor needed by fixed external work; it does not rule out reconfiguring the work creating that corridor demand, and does not validate ignoring it in construction.

With only 5 crop-days of per-case real improvement in the joint arm on the eight fields, spending more time on exact local states is not justified. If revisiting, consider a new **early construction** representation that chooses disjoint seasonal units containing both passage and their main downstream work before those outside tasks are fixed. Do not retry a bigger fixed postprocessing catalogue, simple gated work or plain synchronized batch: those comparisons have already identified the outside-work boundary as a bottleneck. Stage stops at the preregistered failure.

## Reproduce

Build GNU C++23 without extra optimizer flags; source includes GCC O3. The included single-file probe is an offline research tool taking an official instance, a frozen parent output, and a prefix to write four actual candidate answers. It is not a competitive runtime solver or a new official entry.

```bash
sha256sum -c FREEZE_SHA256SUMS
g++ -std=c++23 tests/calendar-test.cpp -o /tmp/ahc023-sweep-unit
/tmp/ahc023-sweep-unit
mkdir -p run build
g++ -std=c++23 src/probe-single.cpp -o build/probe
python3 -B src/gen_fresh.py data/fresh /path/to/official/gen > data/check-manifest.csv
cmp data/manifest.csv data/check-manifest.csv
tar -xzf results/outputs.tar.gz -C run
# Preserve the recorded candidate outputs; development.py uses a clean fixed directory.
mv run/fixed run/saved-fixed
cp results/reference.csv run/reference/reference.csv
python3 -B src/development.py . /path/to/official-dir fixed
```

Use the captured reference for exact deterministic replays; rerunning the timed reference code can choose a different parent. [Gate](FIXED_GATE.md), [case results](results/fixed.csv), [scope diagnostics](results/diagnosis.csv), and [recorded answers](results/outputs.tar.gz).
