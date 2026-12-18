# Reproduce without posting to AtCoder

1. Candidate: decompress candidate_reroute_v1.cpp.gz, then run
   g++ -std=gnu++23 candidate_reroute_v1.cpp -o solver.
   No optimization switch is required: O3 is applied in source.
   Source SHA256: b7d12bc2ffbbc2590e3af638794d9e76bf17bfa45e97a28c2d7edbdd8b550ba2.
   This recorded build's executable SHA256: eda2f555d3b4630bc5a8924f766284daebd9d568326df5944578c6c68c9c1163.
2. Download the official tools ZIP linked from the [problem](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)
   and the published [complete seed list](https://img.atcoder.jp/ahc023/seeds.txt).
   Match ZIP/Cargo.lock and seed/tool hashes in PLAN_PINS.json; compile
   the official gen and vis from the supplied Cargo.lock (locked dependencies).
   Run the official generator in the signed seed order:
   gen --dir in seeds.txt
   Compare all raw SHA256 entries in input-hashes.json.gz before scoring.
3. For any input file, locally run ./solver < in/0000.txt > out.txt,
   then vis in/0000.txt out.txt. Neither command submits anything.
   For a full evaluation use all 2,000 files with one measured solver
   at a time and retain stdout, wall time, hard-limit and RSS.
   The scoring output is exact integer 25 × credited crop-days
   using D−S+1, not a float or a relative-score calculation.
4. Existing immutable receipts cases-00.csv.gz to cases-19.csv.gz
   contain both per-file old/new integers, input/output/stderr hashes,
   times and legality/independent scoring. Combine once in case order.
   Rank equivalent is 1+the number of public CSV users strictly
   exceeding that integer total. Keep the count tied at the same
   total; tie with historical first is not a strict win. The public
   CSV has case errors/non-positive entries at zero for aggregation;
   the final official ranking source metadata is pinned in the plan.
   The included one-use execution script intentionally retains its
   approval/receipt protections. Reading this record does not
   authorize repeating the original solver trials.
