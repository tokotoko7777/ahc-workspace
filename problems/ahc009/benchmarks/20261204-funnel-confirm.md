# AHC009 / 2026-12-04: second unseen confirmation

Public distributed100 result is still **7,363,254,739**; the more general advantage is not confirmed. All cases below were legal and independent scoring agreed with official vis. Fixed clock budget 1525 ms; both arms wrapped serially. Absolute scores across panels do not compare.

| Fresh panel | Control | Experiment | Difference | W/L/T | Experiment worst wall |
|---|---:|---:|---:|---:|---:|
| 48: added wall-end waypoints vs no waypoints | 3,521,961,966 | 3,519,433,966 | −2,528,000 | 19/27/2 | 1.543 s |
| 16: three-/four-step lookahead seeds vs original | 1,234,923,070 | 1,229,679,661 | −5,243,409 | 6/9/1 | 1.542 s |
| 32: four-lane dot against the additive-waypoint control | 2,372,284,938 | 2,367,392,641 | −4,892,297 | 12/6/14 | 1.541 s |

The [raw results](funnel-confirm-mpc-fast.tsv) include case hashes. Each panel identifier in the TSV is the name used by the SHA-256 seed recipe documented in [the previous writeup](20261204-funnel-and-five.md).

On distributed100, the +56,822,475 same-batch net improvement was not entirely due to outliers: +37,775,936 with the top 2 improvements removed and +5,392,780 with the top 10 removed. Its 25 weakest no-waypoint cases gained +37,048,753. That last pattern did **not** transfer to the new 48: the weakest 12 lost 5,743,959. Do not use low baseline score alone as a waypoint filter. Preserve `c5c012e` as distributed100 best, and `6e62e20` as the unspecialized solver.

Four-lane dot reduction saved 12.21% at fixed microbenchmark workload, but the gain did not translate to score on the new baseline; leave it off. The next experiment uses a binomial tail to estimate actual probability mass that can be pulled onto a wall-end cell with a repeat command, instead of using the nearby mass alone. It is not enabled in the best solver.
