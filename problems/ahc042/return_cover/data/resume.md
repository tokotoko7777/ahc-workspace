# Timing-run boundary

The 950 ms benchmark stopped between cases 15 and 16 (one-indexed; only the first arm of the 16th case had completed). The first 15 complete paired rows per arm were retained. All three arms of cases 16–24 were run again in the same order schedule, with the same seeds, binaries, budget and CPU policy. The incomplete first arm of case 16 was omitted rather than mixing it with the restarted pair. The final CSV has exactly three different arms per input hash. This timing boundary did not change any solver code or the predeclared acceptance criteria.
