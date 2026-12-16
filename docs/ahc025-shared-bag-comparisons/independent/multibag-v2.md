# High-Q multi-bag, structural second iteration
No authentic or held-out cases used. All development data from official gen,
seed namespaces in trial4.py / pilot_coupled.py. Parent baseline three.cpp
is the frozen high-D wide30 prototype. Python trial tools use the adjacent
previous recovery directory for the official binaries and seed exclusion list.
Build all arms with GNU C++23; for legal certificate truth audit additionally
build threelog, fourlog and perm4log with -DMULTI025_LOG=1 on their respective
source. Each generation script is deterministic:
  python3 build4.py    # generates four.cpp and extra.cpp from three.cpp
  python3 buildperm.py # generates perm4.cpp from four.cpp
  python3 -B trial4.py
  python3 -B trialperm.py
  python3 -B pilot_coupled.py
  python3 -B cpudiag.py

four: select six movable items total across four bags, enumerate 4^6
assignments, compare proven old and new descending-order prefixes of lengths
1,2,3. Quick exact cutoff verifies the proposed likely extremal loads
against proven old extrema. Ignoring a promising proposal is harmless;
every committed proposal independently lowers sum of squared loads.
extra: larger 3-bag proposal budget 52 per round instead of 18 while keeping
the same physical question allowance and wall cap.
perm4: choose one mobile item and fixed remainder per bag. Query exact
orders of both classes and pair oppositely, accepting only if a strictly
concordant pair existed in the initial pairing, which proves strict
imbalance improvement by rearrangement. Uses true comparisons and caches
across rounds; estimates do not prove any move.
coupled: use cheap four-bag stage for the first third of the reserved
physical queries, then extra 3-bag stage on the same Book/Moments.

Official high-D development 40, lower absolute is better:
three 6,194,632; extra 5,626,358; four 7,577,242; perm4 6,609,783.
All true candidate/frozen outputs pair scored. Wall totals: 5.81s, 9.33s,
12.71s, 3.47s. Relative to three: extra 27W13L, four 2W1T37L,
perm4 12W28L. Generated/attempts/strict accepts/actual physical queries:
three 1304/1060/176/3640, four 295/272/69/1755, perm4 967/805/275/3625.
All three monitored styles' committed edits independently truth-audited.
In CPU fixed subset 8, stage sums secs/cache/miss: three .654/392/813;
extra 1.360/692/1198; four 2.142/170/433; perm4 .098/1014/702. The
full-prefix four-bag proposal stage is compute-limited, not merely
spending excess queries. Permutation proof is fast, but easy accepted
edits do not improve as much as fewer richer triple edits.

Separate fresh high-D development 30: three 4,752,438; extra 4,956,555;
coupled 4,948,598. So neither first cheap then rich nor wider triple
is stable across developer cohorts. Retain original three-bag control.
No adoption or historical claims. Six low/mid protected cases and all
four new modes bytechecked.
