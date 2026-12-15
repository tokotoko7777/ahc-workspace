# Toolchain and measurement

- GNU g++ 14.2.0 (Debian 14.2.0-19), `-std=c++23` with in-source GCC O3 pragma. No optimization, CPU ISA, or fast-math command-line flags. Experiment macros choose arms, ceilings, and measurement logs only. `terminal_solver.cpp` and final bare controls compile with no macro flags.
- Official source zip SHA-256: `8ff26edd91a700f08a4798a997a559b60f37d1a32217bfbaf63b8122bcec1386`. Rust 1.100.0, locked release gen/vis, official source unchanged. Python 3.12.16 independent parent replay.
- AMD EPYC 9V74, benchmark pinned to one logical CPU (7), runs serial; arm launch order rotates per seed. Wall time counts process creation and solver I/O but not the independent legality check or official rendering. In-code limit starts after reading graph data.
- Construct→subtree annealing and continuous clocks have normal execution jitter. Oracle tests and frozen old outputs in `data/fixed-start` are deterministic; full rescans and local updates should give exactly the same tape and p-vector. Local speed is not a promise of AtCoder timing.
