# AHC048 K4 time tape (numerical only, preregistered)

Separate from both the protected 114-equivalent formal solver and the high-q path
geometry feasibility test. Use the previously proved integer 4-color nearest
kernel, objective squared distance per recipe. No real output grid, no official
score claim. Common treatment q19/q95: a draw may not span batch boundaries:
stock q-(used mod q), fill only on first actual batch and exact previous depletion.
When no mix is cheaper in color or it would exceed the exact moving-seam operation
count constraint, deliver the nearest tube directly (do not change fractional stock).
No early refill and no discard operation. End leftovers are paid as D*(V-H),
not deleted. Along committed mixed requests the total used increases by q, hence
the aggregate available stock is a positive multiple of q, so an allocation always
exists before imposing object/operation conditions. Check with direct replay.

New official gen K4 official 1,000 sequences: natural params five, T64000/D700
three, T4000/D1600 three. Only exact fresh fixtures; no original contest inputs.
Fixed diagnostic walks q19 and q95 independently without time limit. At every target
enumerate the true unrestricted optimum and the true constrained optimum, and
compare the fraction of requests where the best allocation and the best color value
are no longer available. Compute legal support count by inclusion-exclusion, forced
ready sum=q, exact wall openings/cuts/refill closures, pours, actual end leftovers,
and per-case error/turn estimate across the whole tape. Do not compare these as the
old static same-ratio stock experiment.

True pruned timing: CPU6 exclusive. First redo 100ms kernel throughput on the previous
fixed 118-query tape, q19 and q95 full/caps, exhaustive and adaptive. Check deadline
after every query; a late query is not counted. Raw measured runtime can exceed by
that last single attempt, explicitly report. This is not a quality result.

Next compare same 180ms CPU cutoff on the new 11 numerical tapes: brute q19,
adaptive q19 (strong true low-q baseline), brute q95, adaptive q95. Commit only complete
requests inside the cutoff. If cutoff hits, rest are the same prefilled legal pure
fallback. The last attempt and bookkeeping can exceed 180ms; no late answer used.
Time includes choice/stock updates, excludes read, initial pure choices and
serialization. Rotate order. Separate timed and no-time diagnostic logs. Independent
replay reconstructs ready stock, every allocation, score estimate, wall count,
no discards and endpoints. Same-q completed prefixes must match the unlimited exact
walk. Preserve the diagnostic bound and file hashes; no official rank interpretation.

Pilot credibility to consider separately connected solver test: high-q adaptive
gets >=950 requests in >=9/11, all 11 legal mass/turns; same-cap vs strong q19
strictly better estimated total by >=0.5% and at least 6/11 wins, still better
without the largest gain, max independently paired deterioration <=8%. These
eligibility checks are not solver adoption. Never discard a case.
