# AHC048 contiguous strip: fixed-work protocol

A structural alternative distinct from the independent early DP. Fixed-work only;
no wall-time decision, no combination with the DP, no official contest seeds or rank claim.
New official gen: natural8; high 6 (K12/T64000/D2500 three; K20/T60000/D3500 three);
short 6 (K6/T4000/D1600 three; K17/T12000/D900 three). All are selected and frozen
without looking at outcomes. Same recipes in every arm. Freeze the old geometry
search over feasible q at fixed unlimited work (only finite kernel) and select its own best.
Six renderers: original individual-dose mirror, direct segment with a separate reserve,
directly refilled segment with no reserve on same row layout, same direct segment in
the new compact 3-row repeating layout, moving only the live-prefix seam in original layout, and the same moving seam in the compact layout. Test all six; do not hide geometry overbudgets.
The variable section is only the rendering of the exact recipes, not the choice of
counts, palette tubes, q, or which targets use fractional recipes. Validate official Rust
score and independent bitset replay; require color-distance sum equal to fixed recipe
up to 1e-8 absolute numerical tolerance and equal rounded error. Check every act
legal, compare total operations, pours, absolute score, and normalized ops by q,
include all triggered geometries. Improvement in materials is not counted as improvement
in geometry speed and must exactly equal D times active-tube count in the direct arms.

Independently of floats, enumerate every sequence of three requested batches for each
q=2..10 with unique complementary filler tube per request. Keep only sequences that
respect ready stock and include equivalent pure deliveries, compare all six renderers
to the exact per-target rational pigment mass vector. A per-cell oracle independently
recomputes components and mixing on wall toggles. It asserts wall geometry,
exact 1g available at each request, exact pigments, no impurities in refill, capacity,
and full dispatch count. Cover head cut, partial residue, exact depletion, refill,
and terminal leftovers without refill. A small kernel certificate is distinct from
official scoring of full legal outputs.

In addition, one unused official-gen with K20/T42000/D400 and q9 and one with
K13/T60000/D700 and q15 are capacity-only fixtures. A support-3 cyclic predetermined
recipe pattern makes all tubes active and already respects their q-unit stock through
equal q/3 increments. No score-improvement interpretation. The old mirrored
geometry cannot hold either pattern at the specified q. Test the new compact
moving-strip output by official and independent replay; retain timings separately.
