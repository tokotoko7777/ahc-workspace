# AHC072: three fixed packets sharing a built relay

**Not adopted.** Previous frozen official 2,000 evidence remains **371st equivalent, 1,256,463,699,857**; same-condition leader mech_39 **1,995,670,086,683**. Those are provenance, not new claims; no new genuine seeds, standings recomputation, official relative points, or submissions in this experiment. The official Rust viewer is used here only to verify moves and legality, alongside independent literal replay. Use [rule provenance](citations/OFFICIAL_EVIDENCE.md), [fixed gate](FIXED_GATE.md), and [method/proof](PROOF.md).

Compared to previous two-caravan parking/borrowing, build a separate reusable supporting tower by borrowing one neighbor slime once. Restore that exact slime after the three services, count both operations, and verify completely rejoined positions, tower heights, ordered colors, floors and home counts. Our control minimizes the same exact packet windows with no relay, separately optimized single relays, and the strongest combination of independent service(s) plus an at-most-two-service relay episode. Three-service treatment requires a strictly cheaper path than no relay individually and a **real** newly enabled outgoing jump in all three, not just a nearby stationary shape.

## Synthetic proof and real fixed dev are separate

The full synthetic both checkers **13→12**: first individual/2-service controls 13 including common suffix, all 3 genuine services 12. Witness construction outside suffix had 1 service 3→4, 2 services 6→6, 3 services 9→8 including setup and rewind. In independent path tests, 201 random small physical boards agree, including 7 finite enhanced trajectories; ordered towers, source-nest departure, and capacity-before-return edge cases checked separately.

| Fixed official generator cohort | Prior frozen output | Bare shortest (`direct`) | Independent single | Best split including two | Shared third |
|---|---:|---:|---:|---:|---:|
| Ordinary 6 | 2,003 | 2,001 | 2,001 | 2,001 | 2,001 |
| Dense/long 4, 20×12, actual 713–766 old moves | 2,964 | 2,964 | 2,964 | 2,964 | 2,964 |
| Total 10 | 4,967 | 4,965 | 4,965 | 4,965 | 4,965 |

All **50** captured/candidate outputs legal, final empty, official Rust and independent replay agree. Two moves improve from directly recomputing fixed-packet paths in two ordinary cases; **none is caused by the relay**. Treatment ties strong two-service control on **10/10**. No move improvement from the proposed mechanism or new ranked claim. Previous protection stays.

## Failure decomposition, same frozen candidate tape

| Subset | Packet windows | Geometric candidates before top-12 cap | Common legal setup/teardown candidates | 0 / 1 / 2 / 3 packets strictly cheaper with boosted path |
|---|---:|---:|---:|---:|
| Ordinary | 47 | 712 | 299 | 290 / 9 / 0 / 0 |
| Long | 32 | 1,557 | 324 | 308 / 15 / 1 / 0 |
| All | 79 | 2,269 | 623 | 598 / 24 / 1 / 0 |

The 623 selected candidates were physically buildable and restorable. In their 1,869 service/candidate combinations, 1,574 (84.2%) admit an actual route taking the newly available longer jump. A packet unable to land at the enlarged station before automatic returns accounts for 216; a further 79 fitting combinations have no path using the longer edge with the fixed service contract. Merely increasing the count of such paths does not produce savings: only 26 service paths lower the exact bare shortest cost, and the strongest candidate's raw total is **2 moves** (setup + teardown costs two). There was no feasible strictly useful three-service candidate on this tape.

One after-the-fact **non-scoring** diagnostic on exactly the same 623 candidates additionally lets the destination tower end in another order, with identical destination position and remaining color multiset and exactly matching outside towers. Compare to the equally relaxed direct oracle. This allows alternate terminal offers in 85 ordinary combinations; changes a shortest boosted length in 19 and one bare service length, but still returns exactly the same 598 / 24 / 1 / 0 benefit census and maximum raw gain of two. Long cases had no extra terminal orders under their fixed packets. No proxy plan was saved as an answer or tested officially. That isolates order as **not the limiting part of this tape**; the destination positions and packet boundaries were never relaxed. The experiment distinguishes working geography from genuine savings, and empirical lack of joint benefit from impossibility on all boards.

All numbers are fixed-work, not matched deadline. Shared compute: 2,106 route BFSs, 895,629 expanded states, 3,013,213 transition checks, summed process CPU about 266ms across ten. Capturing the prior 1.45s solver used the shared CPU-affinity lock, then the probe used the same frozen captured parent in all arms. With no extra wins there is no justification to move on to a same-time adoption test. Proposal did not touch original code or genuine case data.

## Reproduce recorded output hashes

The standalone GNU C++23 probe has file-local GCC optimization and reads input, a fixed parent output, and an output prefix. It is a postprocessor for experiments, not a replacement contest submission. Official gen/vis links and hashes are in [official evidence](citations/OFFICIAL_EVIDENCE.md); build their native executables into build/.

```bash
sha256sum -c FREEZE_SHA256SUMS
mkdir -p build run
g++ -std=c++23 tests/relay-test.cpp -o build/relay-unit
./build/relay-unit
g++ -std=c++23 src/probe-single.cpp -o build/probe
python3 -B src/gen_fresh.py run/fresh build/gen > run/check-manifest.csv
cmp run/manifest.csv run/check-manifest.csv
tar -xzf results/outputs-and-traces.tar.gz -C run
mv run/fixed run/saved-fixed
python3 -B src/development.py . fixed
python3 -B src/summarize.py run/fixed/fixed.csv
```

Source for the protected timed acquisition is [incumbent](src/incumbent.cpp). Generated metadata, [fixed-work ledger](results/fixed.csv), [literal outputs](results/outputs-and-traces.tar.gz), [opportunities](run/opportunity.csv), and [terminal-order diagnostic](run/terminal-relax.csv) are preserved. Re-capturing from the timed source may produce a different baseline and should not be confused with this replay.
