# Clock-budget check after exact stock SIMD CPU gate

The exact prefix scan met the fixed-proposal gate. Use the frozen v1
initial search and unchanged 360ms original graph tail; the only
changes are exact scalar-vs-SSE2 stock accounting and narrow slots.
Run 8 already-explored dev3 at the same 1,700ms, paired per case,
with no new case. Record caller's actual search steps, quality at
handoff, final score, legality, wall and CPU. For a same-clock quality
claim require >=0.25% over frozen v1, positive when the largest case
is removed, >=5W/8, all safe; otherwise still retain the fixed-work
speed result separately. Never evaluate a new candidate on the one-use
v1 fresh64 cohort or the original 2,000.
