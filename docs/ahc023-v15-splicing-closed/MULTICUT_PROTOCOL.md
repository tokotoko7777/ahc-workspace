# AHC023 V15 multi-portal splice: archived-tape-only protocol

Scope: a final, **untimed diagnostic**, distinct from every frozen solver.
Do not generate an input, run an old or new competition solver, read any
fresh/formal case, submit, or modify main. The strong known solution remains
the frozen V3 on its completed 2,000-case record.

## Question and comparisons
A single-articulation domain was present in only 2 / 8 previously used boards;
both tapes exposed the separator in incompatible months. Do two or more cut
edges allow better repair without exhausting the same limited crop inventory?
Split those objections: (i) exact physical reachability of each mixed date
with a bounded repair; (ii) whole-case unique assignment on only that
verified calendar. The independent-region inventory score is an explicitly
unattainable relaxation on the exact same geometry, never an adoption score.
A proof-of-opportunity would merit a future implementable search only if
the archived exact gain is >0.30% over the stronger no-splice control and
it improves at least 4 of 8 boards. Otherwise the splice is not pursued this
session. No amount of gain in this diagnostic updates V3 or its rank.

Exactly 8 previously used boards: dev3 archive indices 0000 to 0007, both
role 1 outputs (repeat 0 and repeat 1) of the archived V13 phase-stock speed
experiment. Verify each input and output against its existing receipt SHA.
Compare the maximum original score, the better of each tape's maximal
feasible-time projection, and the better of each tape's weighted terminal
backbone. Strict and repaired splices fall back to the maximum of these
last two legal no-splice controls. The unit in the solver/profile is unscaled
D-S+1, 25 times this value on each 100×20×20 archived case. Only record a
real objective gain for returned legal tapes jointly checked by the pinned
official Rust visualizer and independent order-explicit Python replay.

## Geometry, bridge and stock rules
All cells plus the virtual field just outside the sole entrance; P and
D+1 are the open boundary dates of a slot. Enumerate only static geometry:
axis stripes and complete BFS-frontier prefixes from four corners and the
virtual entrance, at prescribed 20/35/50/65/80% area tiers. The BFS-prefix
size tolerance is ±8% of the board, choose the smallest physical cut-edge
count divided by the smaller region's area, deterministic ties and
complement deduplication. Region sides at least six cells and at least two
physical cut edges. At most 35 distinct cuts per case. Check both directions,
under maximal projection and weighted-terminal backbone separately. The
opening set at each date is recipient outside × donor inside, with the
virtual root always in the recipient. If disconnected, repeatedly connect
the nearest detached wanted component to the already reached component via
a shortest path in the original two maximal masks' union. This union is
root-connected. Added transit cap 24 cells per phase and 6T over the whole
calendar; a capped proposal isn't known impossible. Connectivity is
actually checked, not inferred from bridge count. No claim of minimum
multi-terminal Steiner tree; cuts are geometry-only, not seeded with points.

After every phase is connected, use one inventory pool by D, sorting crop
IDs in nondecreasing S and irrevocably matching the first remaining slot
with start p<=S. Earlier S is more valuable at fixed D and more restrictive;
if an earlier admissible job and a later job compete for an available slot,
exchange to the earlier job without losing feasibility or value. The
earliest chosen slot leaves the later choices intact. This yields exact
maximal whole-stock score for the fixed slots. A slot occupies only dates
p<q<=D; same-day planting order can process deepest first on a free tree.
For harvest, use connected O_(D+1) as free cells plus due terminals and
open due fields outward from the root. Today's new crops do not appear in
O_(D+1), so their earlier planting cannot block this route. Count infeasible
independent-stock false promotions only after the same physical connection
proof, comparing global score to the sum of two regional copies of stock.

## Hygiene and reproduction
Compile: g++ -std=c++23 src/profile_multicut_tape_splices.cpp -o run/profile-multicut-tape-splices
(no optimization flags needed beyond top of C++ source). The two small
invented 8×3×4 fixtures are runnable via
python src/test_profile_multicut_synthetic.py; retained logs include the
initial flawed positive fixture, whose identical deadline already allowed
a control-only transit slot. The revised fixture has separate D. It
certifies shared-one-stock optimum 3 (false split optimum 6), and genuine
split advantage 5→8 with separate D; official and independent checker verify
all eight emitted synthetic tapes. Generic graph masks independently tested:
23,000 connected-union initial pairs, 14,549 disconnected requests,
14,549 correctly declined at cap zero, 34,432 repair links without cap.
No scoring or runtime test of a competition solver. Preserve even the
failed initial artificial QA note, which had no natural inputs.

On the original host only, original old tape and judge pins pre-exist:
taskset -c 8 python src/exercise_multicut_saved_old8.py from the lane root.
Exact output paths are new, **not replayable by overwriting**; preserve
STARTED/complete and abort on anomaly. Release the same shared system lock
between cases. Similar hardware alone not a reason to combine results.
Native official scoring: https://atcoder.jp/contests/ahc023/tasks/ahc023_a .
Records will provide all output/receipt hashes, case identities without
bundling input bodies, exact controls, and counters.
