# Where the pilot regressed, and what remains after the unmodified tail

The pipeline was timed, so independently launched equal-code arms can commit different prefix states. The candidate and the calculation shadow had **different pre-repair fingerprints in every active case**. The candidate's own pre-repair vs final costs (not a second process) are the correct diagnosis for whether the patch actually introduced an error.

## Worst regressions are before any applied repair

| Ordinary case | Active? | Original 2380 | Candidate prepatch | Final candidate | Certificate gain |
|--|--:|--:|--:|--:|--:|
| 0000 | yes | 293,638 | 343,985 | 343,985 | 0 |
| 0001 | no | 60,166 | no separate phase | 60,166 | 0 |
| 0002 | no | 113,443 | no separate phase | 116,827 | 0 |
| 0003 | no | 107,109 | no separate phase | 104,729 | 0 |
| 0004 | yes | 427,001 | 436,501 | 436,501 | 0 |
| 0005 | yes | 244,701 | 249,101 | 249,101 | 0 |

The worst 0000 candidate had **zero shortage** and searched zero repair pairs; the score difference was already present. Relative to the stock solve, shortage goes 6,800→0, and horizontal/vertical walls change from 0/286,837 to 343,984/0, explaining the exact +50,347. The truncated calculation shadow emitted 304,368 with the old vertical-wall family; it differs from both a normal stocked trajectory and the truncated candidate's chosen horizontal-wall family. Normal 0004 also has no realized repair and unchanged shortage, but rising horizontal wall cost (+9,500). Normal 0005 has the same no-patch pattern and only a higher vertical-wall cost (+4,400). Normal 0002 moved by +3,384 despite no feature activation. Therefore the observed regression is **before any applied local repair**; the output evidence does not prove that truncation alone rather than timed search variance caused the whole 17.15%.

## Strip repair as fixed postwork on the actual complete original outputs

Using the archived output of arm 0 for every case (all old phases were permitted to run), rerun only the earlier one-day certificate as an independent **add-on**, not a new solve or a deployed schedule. Same orientation/shortage pair ranking, up to 32 pairs, parity preservation and official/independent agreement on every one of 14 outputs. The existing activation boundary is unchanged; the two saturated out-of-scope examples are reported only for diagnosis.

| Cohort | Complete old | Old + fixed postwork | W/T/L |
|--|--:|--:|--:|
| Normal 6 | 1,246,058 | 1,246,058 | 0/6/0 |
| Tight 3 | 2,959,087 | 2,844,277 | 3/0/0 |
| Dense 3 | 633,560 | 628,898 | 1/2/0 |
| Out-of-scope saturated 2 | 5,068,227 | 5,009,383 | 2/0/0 |
| Activated set 9 only | 4,557,987 | 4,438,515 | 4/5/0 |
| All 14 diagnostic | 9,906,932 | 9,728,616 | 6/8/0 |

Activated reduction 119,472, 41,544 after removing its strongest 77,928 case. The fixed candidate independently confirms the remedy outlives the original rail search; none of this establishes that it fits **inside** that search's currently allocated 2,380ms. The four improving complete old solves already measured 2.383–2.392s end to end (start-up and output included), and the add-on process needed 3.442–25.538ms CPU for those inputs. These separately measured clocks cannot be added and treated as a same-deadline test. Only consider a later freeze if a **separate late slot** can coexist with the intact incumbent (using its real remaining clock or a deliberately equal larger final budget). Do not restore the failed cut-and-replace approach or expand to saturated inputs based on these same two observations.

Reproduction uses the same [sibling certificate setup](../ahc031-fixed-rail-certificate/README.md) for the standalone diagnostic binary, the official vis, the captured arm 0 outputs, and regenerated pilot inputs:

```bash
mkdir -p run/pilot-output
tar -xzf results/outputs-and-stderr.tar.gz -C run/pilot-output
cp results/stats.csv run/pilot-output/stats.csv
python3 src/poststock_fixed.py . ../ahc031-joint-rail-wedge
```

[Fixed add-on ledger](results/poststock-fixed.csv) and [its outputs](results/poststock-outputs.tar.gz). These data establish a mechanism, not a new rank; the previous 102nd-equivalent result remains unchanged.
