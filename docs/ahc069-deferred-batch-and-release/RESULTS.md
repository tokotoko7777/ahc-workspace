# AHC069 current arrivals; jointly rehome a fixed blocker set, or score exact release time

Both experiments **not adopted**. Keep verified [departure-shapes incumbent](../ahc069-departure-shapes/) with score 1,461,766,259,085 and rank 520 equivalent on the original official 2,000. Leader asi1024 1,981,252,894,878 (gap 519,486,635,793), see the incumbent audit. This study never opened or reran those 2,000, or read other competitors' code. Candidate existing standalone SHA-256 e23f8e2d1f7300f7754b5462765974d4a818289f1385b6eeac06027108aecdc3. Original [problem and official tools](https://atcoder.jp/contests/ahc069/tasks/ahc069_a), archive SHA-256 4a602b749a31f570f797c4b454479c7b9a6e31b25714a83ef7b05cbb287c1069.

## A. Rehome the same 2–3 blockers jointly, only after the actual new arrival

No increase to the original maximum blocker count, original 15 most promising regions, original current entrant, and no unknown arrival input. Freeze the incumbent board before the current decision. For each original candidate region, remove its existing intersecting guests together, reserve the new actual visitor's region, and enumerate the same fixed shortlists of possible recipient plots for each moved guest. Keep variety by 10×10 spatial bucket and deduplicate exact physical cells. Compare strict fee preservation (new perimeter at most historical worst) and an alternative admitting only a true historical fee reduction small enough to still beat the current best net return. Compute exact conflicts by row masks; jointly optimize by small maximum-reward one-per-list packing with feasible-choice-count branching, and compare the same recipient lists in a strong greedy all-orders / first alternate arm and the actual old placement routine. The helper matches 3,000 brute-force combinations. All proposals use true nonnegative fee accounting, never worse choose, and the original owner, masks and area restore exactly after each full snapshot.

8 official-generated inputs produce all legal, exactly official+independently scored original transcripts; 108 sampled busy snapshots (56 natural, 52 high-pond) and **160** eligible 2/3-component trials. Strong greedy, joint exact, and old fixed net were identical in total and individually; **0** improvements. Relax fee preserving with exact allowed losses: same 108 plus 56 entirely new development snapshots (4 inputs); **292** promising placements examined; **0** improvements versus either old or greedy, no branch caps reached. This disproves a cheap improvement from repacking only the same top old blockers with this family; not a global maximum statement. Snapshot tests are fixed only, no same-time or ranking claims.

## B. Exact release calendar and per-cell useful coverage rather than duplicate windows

From current legal occupancy, each cell has a known first free time (now if empty, T+1 if currently rented; ponds never). Earliest start for a k×k anchor is the maximum over its cells. Then earliest useful coverage at a cell is the minimum over anchors whose squares cover it. Inserting one actual current occupant moves the earliest start of precisely its intersecting anchors to at least that occupant's release. The lost useful territory-time on the known calendar is the exact integral of the count difference from now to the finite horizon. One cell is counted only once even if many shifted anchors cover it. Earliest availability is exact conditional on only the currently known leases; it is not a simultaneous packing score or exact forecast of new visitors. 76,809 synthetic grid-cell checks independently enumerate all anchors, coverage cells and time steps.

On fresh official-generated natural 4 and public low-capacity 4 (high ponds, chosen before scoring), compare the same available equal-fee sites. 36/48 sampled crowded direct snapshots (one natural input had none). Compare old 3 snapshot windows, integrated exact anchor losses, and integrated exact coverage losses. In the candidate process no future record is present; record each actual placement first. Only then open the distinct evaluator's next 8/24 actual arrival rows and replay the same non-relocating legal receipt+reserve/placement routine for every current layout. This is a small candidate decision probe with overlapping snapshots, not an online trial or independent-paired leaderboard test.

| Board pool | Arms | Revenue in next 8 | Revenue in next 24 |
|--|--|--:|--:|
| Natural 36 | All three | 9,206,941 | 27,338,605 |
| Crowded 48 | Old windows | 18,479,160 | 51,691,941 |
| Crowded 48 | Timed anchor counts | 18,479,160 | 51,690,763 |
| Crowded 48 | Timed overlapping-cell coverage | 18,445,162 | 52,191,271 |

The current fees are exactly equal on each snapshot. Timed coverage changes sites on 3 natural and 9 crowded snapshots. Its +499,330 future-24 crowded gain becomes **−81,572** after dropping the single biggest gain (+580,902); 2W/44T/2L and −33,998 over the next 8. No convincing advantage to justify larger time cost or whole contest runs. Notice the exact model describes one limited kind of known supply, not the true objective.

## Reproduce

Build official gen and tester into build/gen and build/tester using the URL from the official statement. Compile the checked-in own candidate as the incumbent, no extra flags beyond language.

```bash
mkdir -p build run
g++ -std=c++23 src/incumbent.cpp -o build/incumbent
g++ -std=c++23 src/replay_fast.cpp -o build/replay-fast
g++ -std=c++23 tests/small-disjoint-assignment.cpp -o build/small-disjoint-unit
g++ -std=c++23 tests/earliest-window-coverage.cpp -o build/earliest-window-unit
./build/small-disjoint-unit
./build/earliest-window-unit
python3 src/make_loss_batch.py
g++ -std=c++23 src/relocation-snapshot.cpp -o build/relocation-snapshot
g++ -std=c++23 src/relocation-weighted-snapshot.cpp -o build/relocation-weighted-snapshot
python3 src/make_capture_direct.py
g++ -std=c++23 src/site-temporal.cpp -o build/site-temporal
python3 src/fresh.py run/capture-natural --count 4
python3 src/fresh.py run/capture-stress --stress --count 4
python3 src/fresh.py run/relaxed-fresh --count 4
python3 src/fresh.py run/temporal-natural --count 4
python3 src/fresh.py run/temporal-lowcap --stress --count 4
for c in capture-natural capture-stress relaxed-fresh; do
  python3 src/capture_snapshots.py "run/$c" "run/$c-states"
  if [[ "$c" != relaxed-fresh ]]; then
    python3 src/measure_snapshots.py "run/$c-states" "run/$c-fixed.csv"
  fi
  python3 src/measure_snapshots.py "run/$c-states" "run/$c-weighted.csv" --program relocation-weighted-snapshot
done
for c in temporal-natural temporal-lowcap; do
  python3 src/capture-direct.py "run/$c" "run/$c-states"
  python3 src/measure_temporal.py "run/$c-states" "run/$c-fixed.csv"
done
```

Official legacy captures can differ slightly due to the original wall-clock budgets. The frozen-state archive contains the present-only snapshots and, only for B, separate delayed evaluator files. To reproduce on the exact captured snapshots, unpack it beneath run and copy the matching results/$c-states.csv to run/$c-states/states.csv. Do not pass future files to the selection executable; the driver enforces that separation. Neither unchanged nor newly rejected solution is a contest submission.
