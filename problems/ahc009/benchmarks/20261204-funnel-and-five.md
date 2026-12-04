# AHC009 / 2026-12-04 : funnel, offset crossover, five-move search

Adopted `main.cpp` unchanged at 6e62e200beef87faaa23b9f02d88f4f008685d33: 7,313,041,090 on distributed 100, not a same-case ranking claim.

| Panel | Control | Trial | Difference | Trial W/L/T |
|---|---:|---:|---:|---:|
| Fresh 32: offset join | 2,368,009,641 | 2,368,477,974 | +468,333 | 12/15/5 |
| Dev 16: funnel replaces two ordinary seeds | 1,211,125,356 | 1,220,772,953 | +9,647,597 | 12/2/2 |
| Fresh 32: funnel replaces two ordinary seeds | 2,319,227,979 | 2,320,216,333 | +988,354 | 7/13/12 |
| Fresh 16: five-move sweep on stagnation | 1,218,906,888 | 1,216,898,532 | −2,008,356 | 5 wins |

All legal; each official scorer result matched the independent propagation. Serial benchmark, same 1525 ms solver budget, worst external wall times between 1.54 s and 1.58 s. Panels are disjoint from one another and from the original tuning inputs; do not sum them as an official benchmark.

- **Offset**: same-index auxiliary measured 2,372,268,884 on the fresh panel, after going backwards on the previous dev panel. Neither join design was promoted. See `offset-holdout-funnel-dev.tsv`.
- **Funnel**: two seed routes head first toward straight runs with a wall at their end, then turn toward the goal. Replacing ordinary seeds was unreliable: a single +3,879,441 outlier flipped the 32-case sum positive. An additive seed portfolio that keeps all the ordinary seeds is being checked on separate inputs. See `funnel-holdout.tsv` and `../experiments/funnel-additive.cpp`.
- **Five moves**: a relaxed backwards DP assumes each cell may choose its own move. This safely bounds a continuation that must use one common action for every cell. Compared with independent scatter-based brute force, the pruned search got the same value in 245/245 windows across five official inputs (after six triple passes); it evaluated 48,784 rather than 250,880 complete strings. 48 windows improved. However sweeping every disjoint window at stagnation did worse than the existing randomized restarts at the same time limit and used up to 1.579 s externally. Do not promote; if revisited, spend the extra work on selected high-potential windows only. See `five-dev.tsv`.

Reproduce the five-move oracle from this problem directory, with official tools extracted as `tools/`:
```sh
g++ -std=gnu++23 experiments/five-check.cpp -o /tmp/ahc009-five-check
for seed in 0001 0022 0043 0064 0085; do /tmp/ahc009-five-check < "tools/in/$seed.txt"; done
g++ -std=gnu++23 experiments/five-neighborhood.cpp -o /tmp/ahc009-five-control
g++ -std=gnu++23 -DAHC_FIVE_EXPERIMENT experiments/five-neighborhood.cpp -o /tmp/ahc009-five-trial
```
See README for score runner. For generated panels, seed line i is the first 8 bytes of SHA-256 of `ahc009-workspace-20261204-<panel>:<i>`, interpreted as an unsigned little-endian integer. Panel identifiers match the ledger names; input SHA-256 is in the ledger.
