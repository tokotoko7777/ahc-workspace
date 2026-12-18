# Weighted stock-prefix scan: exact speed study, archived cases only

For each harvest D, let A_s be crop arrivals, B_s be compatible slot
arrivals; both are prefix sums. The number of permanently missed jobs
by s is U_s = max(0, max_{k<=s}(A_k-B_k)). Its weight is
D-s+1, so the lost weight is sum_{s=1}^{D-1}(U_s)+U_{D-1}.
This exactly equals the monotone greedy for all stock counts. Eight-lane
SSE2 prefix sums/max and 32-bit horizontal accumulation are used only
when signed16 capacity/stock bounds hold; scalar fallback is exact.
No target pragma or extra compiler optimization flag.

First: exhaustive assignments and seeded row fuzz in SIMD and forced
scalar. Then identical 20,000 proposals using frozen v1's phase model,
same raw archived dev3 24, byte-identical tapes and diagnostics/states
required. Same CPU and per-case lock as other lanes. A timing change is
eligible for a same-clock archived full T.U. comparison only when
median per-case CPU falls at least 8% and all exact work matches, no
reference failure. Retain provenance and negative timing results.
No new, bundled or official-rank inputs are used.
