# AHC023 composed calendar V3 (archived 8 only)

Combine the already tested stronger single-field phase optimizer with
exact stock-prefix SIMD, followed by arbitrary root-connected calendar
sets with exact cut caching, plus the original legality-preserving
physical finisher (220ms). The warm-only ablation computes the same
connected stage, then discards only the changed connected state before
the same physical finisher. Work does not use newly issued tests,
protected inputs, submissions or editorials.

On four fixed old tapes, the new warm builder and original V2 produced
identical diagnostics, scores and tape bytes at 20,000 proposals. The
separate exact cache disable/enable comparison also preserved all 12
fixed-work tapes/counters; it measures CPU, not score. We do not claim
individually causal score increments for SIMD, caching or tail share
in the full composition. The combined warm-only ablation and two old
full arms are the real matched 1,700ms score comparisons.

At the actual 1,700ms clock on eight old dev3, score **7,035,375
vs 6,970,075** case-wise maximum of the three controls: **+65,300
(+0.9369%), 8W**, smallest win +5,250, without biggest win +54,325.
All 32 outputs were native and independently valid, candidate maximum
1.715205s. Before and after the tape end, raw values remained higher
than the previous full connected arm (281,156→281,415 vs
278,000→278,596), so early calendar improvement no longer vanishes.
Warm-only absolute total: 6,923,100; old V2 6,941,775, previous
connected 6,964,900. None of them is an official aggregate.

The standalone compressed file defaults to arm 7 with no arguments:
this adjustment was made separately after the declared first screen
and was compiled with only g++ -std=gnu++23. The first screen used
arm 7 of the paired research T.U. It never substitutes for the
protected frozen-V1 official replay. The next 40 old cases are
preregistered; wait for spare shared clock capacity to run them.
