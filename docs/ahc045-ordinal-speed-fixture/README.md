# AHC045 ordinal sampler compact index and scratch reuse

Separate exactness-only fixture for the ahc045-early-condition-fixed study. No change to the official retained solution and no wall speed claim. Starting from equivalent ordinal constraints and initial integer positions, compare the original inclusive proposal interval code to shared scratch allocations and precomputed two-bit incidence flags. The trials include disconnected, coincident and near-tied edges, duplicate constraints, satisfiable selected truth but often-inconsistent starts, both proposal schemes and deterministic draws. Compare every final coordinate and every actual work counter, and independently verify that all previously satisfied exact edge keys stay satisfied.

```bash
mkdir -p build
g++ -std=c++23 tests/fast_axis_equivalence.cpp -o build/fast-axis-equivalence
./build/fast-axis-equivalence
```

2,400 matched repair trajectories, 73,714 generated predicates, 25,567 initially violated. The same change was also proved byte-identical on the 192 prior fixed real-dialogue development configurations.
