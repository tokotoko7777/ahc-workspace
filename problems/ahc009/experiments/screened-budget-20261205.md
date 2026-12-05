# AHC009 absolute search-budget check

The solver logic was unchanged from `60fbeb57b7c65882f896649f36d1b7ec4c3840ed` (nominal 1525 ms). Candidate `9026b2953245a23342c3f2229aad41b52fee38e4` changes the absolute budget to 1875 ms. GNU C++23; same serial benchmark, official vis plus independent scoring, alternating order.

- Fresh 40: +2,040,456 (34/1/5), longest 1.889511 s, all legal; paired ledger at `b140c027a93cecac88c42513f61b02b0bd080552`.
- Official distributed 100: **invalid benchmark**, stopped at candidate on input index 0083 when outer wall exceeded 2 seconds. 83 completed exact pairs totaled +13,634,796 (66/8/9); this is not an official-100 total or an adoptable score. Maximum wall among the completed candidate measurements: 1.888506 s. Cause of the outlying wall measurement (scheduler vs computation) not determined. No retries are substituted to claim all cases passed.
- Decision: retain the earlier verified 7,513,058,597 at 1525 ms. Try 1700 ms (replace the single `milliseconds(1875)` in the archived candidate source with `milliseconds(1700)`) with a full fresh serial run and compare headroom. Separately test the same-budget binomial run-route alternative. Do not claim a speedup from increasing the budget.
