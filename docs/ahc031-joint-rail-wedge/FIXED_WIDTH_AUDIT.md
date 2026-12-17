# Fixed-width gain and existing local search

The fixed-width experimental arm is **not adopted**. It operates on full frozen outputs and gets additional after-the-fact CPU work, not a share of the same 2,380ms solve. Therefore the 2.065% relative reduction does not identify the effect of the new neighborhood under equal time and must not change the previous 102nd-equivalent version.

## What was already in the incumbent

- The protected standalone has AHC031_RAILS=15 and a total deadline of 2,380ms. It reserves 0, 53 or 215ms by the actual minimum slack across days and the existing count-based rule. The 53ms cases omit the multi-day `railpath31` entirely; the 215ms cases may run it after fixed-width construction. The default task's 3s limit is different from that local engineering budget.
- `rails31::fill` already changes the number of rooms in fixed-width rails, selects arbitrary room IDs instead of contiguous rank blocks, and uses one-transfer / one-for-one swap repairs. Its ordered boundary placement is already exact for a supplied order where the full DP is called. `railspatch31::patch_day` visits several day/orientation orders, considering random one-transfer / one-for-one exchange and refitting affected rails to actual walls.
- Existing `railpath31` also takes a fixed pair of rails lasting multiple days and optimizes the exact cost **over its generated paths**, with old cuts, cut reuse, up to 18 sampled one-room move/swap attempts and a 12-state limit. Thus non-contiguous labels, fixed widths, and layered DP are not themselves new. The measured distinction is the combination of same-outer-span adjacent rails (both orientations), exhaustive complementary subset **scoring** for up to 12 labels (only 24 layout candidates/day survive), and assigning multiple rooms at once from masks chosen by their exact area-only shortfall before shape DP. The cohort changes one window only.

## Fixed development diagnosis

| Incumbent reserve | Outcome (W/T/L) | Before → fixed-width | Saving | Excluding largest single gain |
|--|--:|--:|--:|--:|
| All 12 | 7/5/0 | 4,218,470 → 4,131,360 | 87,110 (2.065%) | 3,108,600 → 3,062,168; 46,432 (1.494%) |
| 53ms, 7 | 6/1/0 | 3,913,753 → 3,827,469 | 86,284 (2.205%) | 2,803,883 → 2,758,277; 45,606 (1.627%) |
| 215ms, 5 | 1/4/0 | 304,717 → 303,891 | 826 (0.271%) | 211,947 → 211,947; 0 |

The two largest single gains were 40,678 and 33,320. Excluding both leaves 13,112. Actual shortage cost reduction is 73,100 + 7,700 = 80,800 (92.76% of 87,110); 73,100 alone is the tightly packed layer. Frozen-old stop-clock may vary when recaptured. The 53ms row contains all six stress instances plus one natural. A promising stress fixture's fixed-width driver costs 171–218ms CPU (five stress wins), with old-plan capture and wall/width pre-screen separate, so the effect specifically cannot be separated from extra work with the supplied runs. Per-fixture figures are in [the audit output](results/fixed-width-audit.txt); recompute `python3 src/audit_fixed_width.py`.

## What would justify a time comparison

A separate low-cost hypothesis: keep one day's two adjacent rails and enumerate masks only where there is actual remediable local deficit. Build an exact shape only for a small certified shortlist. For unchanged outside, let absolute shortage minima over a proposed mask be `Amin` (already ×100), its total internal cross-cut length `Lnew`, and let signed old cost relative to neighbors be `Uold = Aold + deg*Lold - 2*Oold`. Let `Omax` be an upper bound on how much the new horizontal cuts can overlap the neighbors, counting each neighbor separately; a trivial bound is `deg*Lnew`, and the sum of the largest legal overlap rewards per rail is tighter. If `Amin + deg*Lnew - 2*Omax >= Uold`, the mask cannot strictly improve this fixed surrounding context. In the other direction, if `Amin + deg*Lnew < Uold`, **some inexpensive minimum-shortage construction already guarantees** an improvement even if it shares no new cut. Evaluate and verify every accepted replacement with the complete local invariant, and leave the wall/area floor unchanged. The lower bound is conditional on keeping both neighbor days fixed; it must not prune a joint window where those days move unless a valid bound for moving neighbors is added.

First validate the screen and cheapest legal construction against exhaustive small positive-integer heights and unknown neighbor wall clips. Only consider a small fresh fixed trial if such a reversible filter permits useful progress within a fraction of the short-stress rail budget. A later equal-time experiment has to compare unchanged full incumbent, incumbent with identical time assigned to more ordinary local constructions (preserve its front schedule), and this one mask stage, with the exact same final deadline. Until that evidence, the 171–218ms add-on has no promotion case. Do not open the genuine 2,000 or use these twelve debugging cases for adoption.
