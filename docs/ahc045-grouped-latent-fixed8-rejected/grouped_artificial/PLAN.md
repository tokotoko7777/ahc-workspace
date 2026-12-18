# Consecutive constrained edge blocks, still the same float sums
Keep exact inactive-distance skipping. Each consecutive span sharing the
same larger edge has an increasing original array order and a compact
list of smaller indices. Hoist larger squared length and accumulated
delta within that span, without sorting or combining comparisons. Any
self-pair remains zero. Re-evaluate dx,dy for live gradient scatter after
all deltas instead of storing inactive slope memory. Keep original
division order (do not reassociate delta/d times numerator). Gates: same
optimizer, force/delta bit equality, particle output equality. Same-work
profile 16 original and 16 independent artificial graphs, >=10% aggregate
vs eager and no >5% case regression. Count roots and CPU separately from
score claims. Zero-margin finite float model only. No real.
