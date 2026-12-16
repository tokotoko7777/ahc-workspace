# Pair-of-witness passive check
Both real witness inequalities come from the same chronological ring (64),
oriented nonnegative. After the existing checks and the one-witness test miss,
rank real oriented observations by signed mask overlap with the target. Check
unordered pairs among the six best; test the opposite target too if needed.
The proof retains integer coefficients -3 through +3. At each decreasing rank
block match the negative units only with already available higher-rank units.
Strictness follows from any matched units, surplus positives, or at least one
strict real witness when the residual is zero. No known-equal comparison is
inferred from merely equal ranks. Every proved sign is checked against reality.
A necessary cardinality filter skips a pair if the sum of residual coefficients
is negative. It cannot change outputs or infer any new signs. Clock measures
thread CPU; invocation into the proof includes shortlist and both directions.

Reproduce from the same directory:
    python3 inject.py
    python3 two_inject.py
    g++ -std=gnu++23 two_shadow.cpp -o two_shadow
    g++ -std=gnu++23 -DTWO_COUNT_FILTER two_shadow.cpp -o two_filtered
    taskset -c 5 python3 eval_two.py two_shadow
    taskset -c 5 python3 eval_two.py two_filtered
    python3 two_report.py

Fresh dev namespace residual-shadow/two/v1, 24 inputs, D=2,3,4. No held or
original input used; original seeds read only to enforce disjointness.
The complete solver must equal frozen and independent official transcripts.
Passively proved extra signs do not measure an adaptive score benefit.
