# Library proposal: exact weighted monotone threshold scan

One slot with threshold P can accept one job with date S ≥ P, with
common final date D. The exact max-weight greedy processes S in
ascending order. Let A(S), B(S) be cumulative jobs and slots;
unserved jobs through S equal the positive prefix maximum
U(S)=max(0,max_(i≤S)(A(i)−B(i))). This monotone max follows from prefix
availability; weighted losses telescope to sum(U(S))+U(D−1).
SSE2 computes prefix sums/max in 8 signed-16 lanes with 32-bit
reduction; verified capacity limits and stock prefix bounds enable it.
Larger or non-x86 inputs take exact scalar fallback. No CPU target pragma.

Compile example.cpp with g++ -std=gnu++23 (or define
AHC23_FORCE_SCALAR_STOCK), run; the expected exact value is 6.
The nonnegative stock row must remain the one loaded; the caller
supplies an honest bound on total slots. Counts are unsigned16.
Tests cover 53,632 brute-force assignments and 55,000 edge/random
rows in both SIMD and portable scalar. Existing 24 official-generator
development cases, matched 20,000 annealing proposals per arm:
all 24 tapes and diagnostics identical; both true replay and official
native vis agreed for all 48. CPU totals 5357.729→4208.553 ms;
median per-case CPU ratio 0.7999 across same host/CPU.
This is a fixed-work speedup, **not a score improvement or rank claim**.
Strict independent clock-screen plan accompanies the code. No fresh
or official system cases were involved. The previous incremental
threshold-tree experiment did not beat this workload because rows
are already deduplicated and updates often share a harvest date.
