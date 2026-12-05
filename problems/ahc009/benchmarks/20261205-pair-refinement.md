# Pair-refinement research (2026-12-05)

Adopted benchmark remains **7,497,190,512** on the official distributed 100. The system-test comparison is unverified.

## Why preserve a second route?

On one inspected board, the old and current solvers reached identical commands before initial perturbation. The old solver entered pair refinement at 47,932,757, then found 60,139,941. The current solver entered at 49,993,008 and reached 50,756,923 in the same phase. The start retained by the older solver occurred as an earlier candidate in the new solver, but a higher immediate score displaced it. [Phase trace](pairphase-trace-summary.txt). This is a historical diagnostic, not a recipe keyed to the input.

## Matched allocation tests

| Change | Dataset | Candidate minus baseline | Wins/losses/ties | Excluding top 2 gains |
|---|---|---:|---:|---:|
| Use old coordinate evaluation for first two perturbations | development 32 | −8,314,240 | 1/25/6 | −8,555,168 |
| Visit pair windows in both time directions | separate development 32 | −1,500,018 | 15/15/2 | −3,105,213 |
| Give a diverse near-elite route a contiguous block of attempts in pair refinement | separate development 32 | −136,426 | 15/13/4 | −1,470,051 |

All matched outputs were legal and official and independent scores agreed; none of these changes was adopted. [Legacy ablation](legacy-restart-dev.tsv), [reversed pairs](reverse-pair-refine-dev.tsv), [entry bank](pair-entry-bank-dev.tsv).

Next: [a separate route with its own incumbent](../experiments/pair-dual-lane.cpp), rotating back to the main search between attempts. Unlike the block allocation, it saves useful intermediate gains in the secondary route even when the global score does not improve. Compile with `g++ -std=gnu++23 -DAHC_PAIR_DUAL_LANE pair-dual-lane.cpp`. Its validation remains separate from the selected historical cases.
