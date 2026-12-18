# All inactive ordinal terms have exactly zero gradient
The protected AHC045 latent coordinate fit computes sqrt and slope for
every observed-edge row before checking if any comparison is violated.
First form the identical float squared distances. Monotonicity of finite
positive sqrt lets us discard all unequal-order failures where small^2
<= large^2. When squared predicts violation, compute the same sqrt and
repeat the old strict delta >0 test (rounding may make a tie). Cache that
sqrt per evaluation. Scatter slopes only if nonzero delta, keeping edge
and comparison iteration order fixed. No changed objective, precision
or optimizer settings, no fast-math or ISA requirements.

Eager original, lazy distance cache and ascending edge sweep, lazy with
ready bitset sparse ascending sweep, and hybrid chosen from previous
active count with fixed threshold 60%. Include shape/convergence shifts.
Require byte-identical force and optimizer trajectory, all particle final
coordinates, identical accepted compared ordinal examples. QA for ties,
zero length, duplicated comparisons, conflicting gradients and deliberate
all-active loops. Check mathematically finite inputs and old exact 1e-10f.
Measure both gradient kernel and full synthetic 8-particle ×60-step CPU
on distinct N160–800 graph/observation shapes, with ratio/guard against
dense slowdown and actual counts. Strict same work first; no extra
particles/ranking inference unless separately matched. No real, official,
native judged runs or unused data. Only a speed proposal if evidence.
