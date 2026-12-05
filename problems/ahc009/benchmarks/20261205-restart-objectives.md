# AHC009: adjacent-pair and late-restart experiments

Incumbent: `69512eb9146912035e740c469e50d7b355ca783f`, GNU C++23 standalone. Best official distributed 100 score: **7,497,190,512**. No system-test equivalence or merge claim.

| Change | Paired development score | Result |
| --- | --- | --- |
| Pack two-command score computations without changing per-candidate addition order | 2,481,582,648 → 2,481,959,597 (14/8/10, +376,949; without top two gains −562,669) | Reject; faster kernel alone did not transfer consistently under the same budget. |
| Alternate late restart objectives with arrival reward shifts −190 and +600 | 2,453,955,967 → 2,450,192,607 (16/15/1, −3,763,360; without top two gains −4,332,633) | Reject; the worst case lost 4,150,588. |
| Keep the ends and transplant an exactly scored middle from an alternate seed | 2,460,400,142 → 2,458,708,621 (11/21/0, −1,691,521; without top two gains −1,950,998) | Reject; original objective used for every candidate and promotion. |

The packed implementation matched fixed-work action hashes on all eight checked boards and was 18.6% faster on the fixed workload. The tilted test matched all 1,196 decisions from a direct propagation check. The middle-patch checker agreed with full DP reconstruction over 1,246 candidate replacements on four boards. All three probes each produced 32 legal outputs per arm; the official scorer agreed with the independent scorer on every run. Timings were serial; the maximum candidate runtime for the three probes was 1.542 s.

## Reproduction

1. Retrieve the official tools zip linked in the problem statement and build `gen` and `vis` in release mode.
2. Build the incumbent `main.cpp` from the above commit using `g++ -std=gnu++23 main.cpp -o baseline`. Build the trial `.cpp` from `experiments/` using the same command. For `packed-pair-dot.cpp` alone add `-DAHC_PACKED_PAIR_DOT` to enable the experimental kernel.
3. Generate 32 decimal seeds, one per line, from the little-endian integer of the first eight bytes of SHA-256 of `ahc009-workspace-20261205-{panel}:{i}` for `i=0..31`. The panel names are `packed-pair-dot-dev`, `tilted-restart-dev`, and `middle-patch-dev`. Run the official Rust `gen seeds.txt` for the corresponding panel.
4. From the problem directory, run `python3 benchmark.py in ledger /path/to/vis ./baseline ./trial` under quiet, comparable conditions (one arm at a time). The time-limited search can choose different commands on replay; the TSVs store input and output hashes for the recorded comparison.
5. To run the direct tilted check, build `g++ -std=gnu++23 experiments/tilted-restart-check.cpp -o tilt-check` and run with each development input `0000.txt` through `0003.txt`.
