# No solver changes: exact upper-triangle distance accumulation
The strict linear observed-constraint gradient is separate. In final latent
fits the unchanged solver also accumulated every pair's expectation for every
particle. Each dense row is regular, unlike sparse constraint edges. In a
standalone reusable experiment compare old flattened key (per key / and %)
against strong direct nested scalar, scalar split coordinates, and only then
SSE2 square-root/add for four independent columns. Every pair receives samples
in the same temporal order and all per-pair arithmetic and accumulation retain
IEEE binary32 operation order. O(n) AoS-to-SoA conversion and all setup are
included; no architecture pragma, no FMA, approximate sqrt, or fast-math.

Gate correctness on all n/stride tails, duplicate point, signed zero, tiny
value, repeated updates, empty row, and independent scalar comparison.
Compare two disjoint artificial sets. N>=128: at least 10% faster than the
strong nested scalar in both sets and pooled, no case>5% slower; compare
small, regular and main N=800 separately. Synthetic-only work; bit-for-bit
component eligibility does not imply full solver CPU or quality. All existing
solver, phase clocks, public inputs, unused and formal protected. Reproduction
must not need downloaded code or inputs.
