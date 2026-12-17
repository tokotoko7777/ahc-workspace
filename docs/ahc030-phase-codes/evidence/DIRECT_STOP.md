# Interrupted direct backend proof
The first evaluation directory and input-zero plan were created at
2026-12-17 07:50:49.473 UTC (16:50:49.473 JST). The last complete JSONL
record (30th) was written 07:52:26.180 UTC. A 31st fixed official prefix-only
output finished 07:52:26.193 UTC before its posterior computation. It is
not a completed row. The evaluation was then explicitly interrupted
(SIGINT, exit 130); no automatic restart. A conservative latest bound on
the interruption is 07:53:24.946 UTC (16:53:24.946 JST; subsequent FFT
source file creation). The exact second of exit was not captured by the
command session. No wall-time comparisons use this interval.
Command pinned to CPU8, OMP and OpenBLAS one thread; short Rust physical
validation subprocesses run in sequence. For the completed natural-01
128^3 tensor, 16MiB final dense probability and 61.885MiB all stored
prefixes, estimated 150-200MiB intermediate arrays plus runtime libraries
(no retrospective RSS reading). Natural-01 took 75,687.26ms process CPU
for four arms including 24 timed-independent numerical replicates.
Retain all 30 completed lines as the equivalence reference, not as a
separate cohort or additional evidence for the screen.
