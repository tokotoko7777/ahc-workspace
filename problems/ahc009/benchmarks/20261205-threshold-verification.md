# AHC009: strict score milestone and replay

The numeric goal is **strictly above 7,547,834,181**. On the official distributed inputs, the success record must be a single solver run scoring at least **7,547,834,182**, not a sum of per-case selections. The historical judging inputs are not proven identical.

- Latest observed unchanged-source reference: **7,498,058,847** from commit `69512eb9146912035e740c469e50d7b355ca783f`. Its [frozen actions](official-bank-rollout-control-actions.tsv) were re-scored by the official scorer, the separate float evaluator, and a new integer evaluator.
- Nine older archives, aligned on case and input SHA-256: taking the best **after the fact** gives **7,518,710,920** (+20,652,073 across 52 cases). This diagnostic is not executable solver performance, is still 29,123,262 points short, and is dominated by 3 cases. It suggests not relying exclusively on finding the old routes again. [Input-checked table](hindsight-nine.tsv), [reproduction script](../experiments/hindsight.py).
- The [integer scorer](../exact_score.py) stores the expected reward numerator with common denominator (d^k) after (k) commands propagated backward for decimal forget probability (m/d). A successful transition into the goal receives the corresponding remaining-time reward and stops; each layer is an integer weighted sum. Exact mathematical half-up rounding happens only once. The integer scorer independently matched all 100 records in the current archive and all 100 in the archived scalar suffix-bank trial.

## Record the actual successful run first

Given completed paired ledger `LEDGER`, write the actual passing arm's full outputs before re-running the timed solver:
```sh
python3 problems/ahc009/benchmark_report.py "$LEDGER" --archive sweep > result-actions.tsv
python3 problems/ahc009/replay_action_archive.py result-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"
python3 problems/ahc009/exact_score.py result-actions.tsv "$AHC009_INPUT_DIR"
```

Check all 100 legal, archived input and output hashes, per-case scores, worst runtime, and untuned-case evidence. Store the original run's immutable source commit, frozen output archive, official tool digest, input manifest, timing, same-condition control and reproduction commands. If the mathematical score ever differs from the official implementation at a rounding boundary, report the discrepancy, use official scoring for the benchmark, and do not silently replace or average the scores.
