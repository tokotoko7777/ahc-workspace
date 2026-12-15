# Environment

- GNU g++ 14.2.0 (Debian), `-std=c++23`, in-file GCC O3 and ordinary loop-unroll pragma for four independent evaluations. No extra optimizer, ISA, fast-math or include flags. The named standalone files also need no mode flags.
- AMD EPYC 9V74, solver runs serial pinned to processor 7; case by case arm order rotates. Wall time counts process startup, read/search and stdout but not official rendering or independent parity replay. Rust stable 1.100.0 with locked official source; Python 3.12.16.
- Official tool URL/hash in reproduce.sh. Development, holdout and bare seeds are disjoint from bundled 100 seeds and both previous research groups. They are not claimed to be the 150 contest inputs.
- Local search stops by a wall clock. Complete rotor replays and fixed-trial digests are deterministic. Terminal iteration counts (and the exact final scores of time-budgeted arms) may fluctuate.
