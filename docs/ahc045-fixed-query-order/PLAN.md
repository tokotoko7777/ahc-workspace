# Fixed future query cover: fit remaining query count, not number of extra bits
Earlier minimum query cover ties by expected count of extra reconstructed
receipts. These aren't interchangeable: a receipt that needs its own query
is worth more than an incidental bit covered by many remaining options.
Use residual hard-count DP, stationary expected-count DP, and a two-step
posterior cost-to-go with public simulated query-coverage distributions
conditioned only on actual observed masks. All safe actions maintain the
same minimum guaranteed remaining query count; no false certificates,
full virtual reply equality and no adaptive future-request substitution.

New synthetic banks A88/B104, same four geography models, 512 test worlds.
Q scopes all fixed preanswer as before; triple unions and original exact
interval guard retained in every arm. Independent 64/128/256 publicly
simulated pilot worlds indexed by common slices. Hard DP constant.
Compare old first-required tie by expected recovered bits 64/256 (arms0/1),
any minimum-safe candidate with 256 coverage counts (2), stationary expected
residual fitted with 128 (3), posterior finite two-step fit with 128 or 256
(4/5), and two-step 128 with no updates (6). If coverage posterior has
<16 worlds, fall back to the unconditioned pilot. No guessed answer is
used for scoring. Per-case maximum expected coverage before actual samples
not an official rank evidence. Gate >=5% actual question count vs both
stronger 256 controls, pooled, ordinary and both banks, no wrong receipts.
No real/unused/formal or physical rank comparisons.
