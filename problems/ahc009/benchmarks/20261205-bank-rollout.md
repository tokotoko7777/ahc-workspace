# AHC009: prefix search with a legal suffix bank

The previous feedback-bound experiment could overvalue prefixes from which different hidden cells would require different follow-up actions. This trial instead chooses one legal, fixed suffix per prefix and scores the complete string exactly. The suffix bank consists of the four best seed routes after their first three coordinate passes. A width-six beam extends the prefix one command at a time through turn 136, rolls the surviving mass, and keeps the best fixed suffix as a concrete completion. Add the winning sequence as one candidate for the incumbent's normal refinement. The solver remains entirely open-loop.

The bank DP is (V_j(t,x)) for route (j), time (t), and surviving cell (x). A prefix is ranked by its earned reward plus `max(j, dot(mass, V_j))`; it never uses `dot(mass, max(j, V_j))`. The latter would incorrectly exploit knowledge of the hidden cell. The selected completion is one executable 200-command output. The beam and duplicate rule are heuristics, not an optimality guarantee.

Build the trial with `g++ -std=gnu++23 experiments/bank-rollout.cpp -o candidate` and the incumbent from `69512eb9146912035e740c469e50d7b355ca783f`. Use the official tools and `benchmark.py` with the same inputs and wall budget. The dev panel uses seeds derived from the first eight SHA-256 bytes of `ahc009-workspace-20261205-bank-rollout-dev:{i}` for `i=0..31`, interpreted in little-endian order. The fixed-work check builds with `g++ -std=gnu++23 experiments/bank-rollout-check.cpp -o check` and compares predicted score to independently rescoring the full result with the existing generic DP.

Status: paired development runs pending. Incumbent remains 7,497,190,512 on official distributed 100.
