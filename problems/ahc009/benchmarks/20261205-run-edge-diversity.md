# AHC009: diversify the two deterministic run seeds

An offline maze audit found an internal vertex whose deletion forces a detour of at least six steps on 0/100 official distributed boards and 0/32 separate dev boards (internal means at least six graph steps from each endpoint). There were mandatory vertices on six official boards, all near endpoints. The union of shortest paths had a median 120 cells on official100, versus median shortest distance 30.5. This suggests looking for alternate route seeds rather than carving the whole board around a single required bottleneck. Statistics and script are diagnostic, not case-specific solver rules.

## Replacing the second run: rejected

The incumbent's first run covers a set of directed unit edges. Charge 1.35 per reused interior edge to the second run search to encourage a different route, instead of the older experiment's penalty only on shared run endpoints. Keep the first run and the rest of the solver unchanged. [Source](../experiments/diverse-run-edges.cpp).

- Dev32: 2,501,914,867 → 2,508,848,032 (+6,933,165; 5 wins, 10 losses, 17 ties). Removing the top two gains gives −4,491,956; one board contributed +11,280,615. No untouched/official promotion. Legal and exactly scored on all 32; maximum trial runtime 1.54667 s.
- The alternate increased the mean number from 25.0 to 44.47 of first-80 differing commands from run one, with distinctness increasing on 26/32. On average raw score of the new route was weaker. Mean score of the alternate after three coordinate passes was 2.885M below the better of the two old run seeds; after ten passes, 1.965M below. There is real route diversification, but wholesale replacement is harmful in many cases.
- The largest full-solver improvement had an alternate seed at +11.78M over the better old run after three fixed coordinate sweeps and +9.46M after ten. Several full-solver losses had worse alternate seeds after shallow polishing. This motivates testing a general early ranking rule on new cases, not matching against particular boards.

## Preserve both regular runs and screen the alternate: testing

[Candidate](../experiments/diverse-run-screened.cpp) keeps both incumbent runs. Try three sweeps on the edge-diverse candidate but only add it to the deeper seed phase if it beats the regular run seeds by 0.5M and is within 3M of the current best after cheap polishing. Avoid new computation when redundant or too near the limit. This is tested on an entirely new development panel.

Build with GNU C++23 without extra flags. Use official `tools/gen`, `benchmark.py` and `benchmark_report.py` under comparable serial conditions. Panels are generated from the first eight SHA-256 bytes of `ahc009-workspace-20261205-{panel}:{i}` interpreted little-endian for `i=0..31`; replacement uses `diverse-runs-dev` (different case hashes from the older experiment), screened uses `diverse-run-screened-dev`. The score target is 7,547,834,181 on the official distributed 100 set; meeting it alone does not establish a same-input contest first place.

Screened dev32: 2,414,105,881 → 2,416,480,924 (+2,375,043; 7 wins, 7 losses, 18 ties; +116,955 after removing the top two gains). All legal, both scorers agree, worst case −204,795, max candidate 1.538674 s. It narrowly passed to the untouched40 test. No incumbent change; this is a developmental score.
