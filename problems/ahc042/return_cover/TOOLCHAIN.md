# Environment

- g++ (Debian 14.2.0-19) 14.2.0, GNU C++23, in-source `#pragma GCC optimize("O3")`, no extra optimizer/ISA/fast-math flags. Macro flags in the experiment select time limits and arms/trace only. The two named solver files compile with no defines.
- AMD EPYC 9V74, serial CPU affinity 7. Runs alternate branch order by seed. Wall time counts process startup and stdout, but not official renderer or independent validation after stdout. Rust 1.100.0, official source unmodified, locked release build. Python 3.12.16.
- Official zip URL and SHA-256 in reproduce.sh. Generated seeds are checked against the distributed starter inputs and both prior experiment sets, not assumed to be contest inputs.
- Clock-based search means costs can differ by one or more moves after wall-time cutoffs. The standalone primitive replay, solver bounds, static audit board hashes and finite subset/cut checks are deterministic.
