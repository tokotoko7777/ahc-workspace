# K5 portfolio pilot: three known physical cases, no adoption or rank
 
The three K5/T16,000 inputs frozen before this pilot are the same three as the geometry benchmark. This is a transfer/smoke pilot, **not** held out and not the official 2,000. No change to the 111-equivalent artifact. One worker CPU6 under shared flock. Hard external 3s; desirable pilot margin all wall ≤2.60s. Deadline in all four arms 2.400s from the same earlier line in C++. No repeated failed examples or replacement samples.
 
- A: frozen 111-equivalent binary, explicit dual-portfolio 0.
- B: same candidate compute as C and D, both q19 and q38 ahead of old, but never select either.
- C: same compute, select lower cost of q19 and in-run old.
- D: same compute, select lower cost of q19, q38 and in-run old.
 
New CLI only, K5 and T≥14,005; q19 by start+100ms, q38 by start+160ms, fixed cutoff checks. If uncompleted score is infinity; legal old search uses the original same deadline and always runs. No additional old time granted. Both recipes/turns/score must match the geometry stage and independent hashes in all B/C/D. Carry weight hashes to confirm same candidate compute; measure actual old warm/call/complete counts and old solution costs B/C/D vs A. Execution order ABCD, CDAB, BADC for cases 0/1/2.
 
Fixed-work K4 T12,004 probe constructed earlier by official gen, compare A and pilot D with work=30, exact output bytes, fixed-work SEARCH trace, official Rust/independent two replays. No candidate slot or default-mode changes outside K5 gate. Score any missing execution or mismatch as failure, no replacement. Pilot supports next prereg design only if all valid ≤2.60s, both q branches complete and match the fixed recipe (all 9 pilot B/C/D), D strictly better than A and B on each of the three. Record C separate no pass prerequisite; no claiming same-time effects on a genuine sample without later new independent gate. No external submission/main/old official cases.
