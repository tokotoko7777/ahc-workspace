# Library proposal: lazy exact rejection sampler over declared supports

An expensive candidate draw does not need to fill variables that an earlier
predicate will never read. Declare each predicate's full support, sample on
first read, and stop on a proved false predicate. Budget-out worlds are not
accepted or written. Reordering the predicates changes work, not validity,
provided random variables use a fixed (attempt, variable) draw key and
predicates are pure on their **declared** support. Repeated use of a variable
within a predicate or across predicates finds the same value. The view
exposes only that predicate's declared positions in their input order;
an undeclared read through the view throws. No coordinate, distance or
contest query logic in the header.

Example: draw four digits; keep assignments with first digit no greater than
third, and an even sum of the second and fourth. The deterministic demo
generator here is for reproducibility, not cryptographic or general RNG use.

\`\`\`cpp
#include "lazy-conditioned-sampler.hpp"
using namespace ahc_lazy_conditioned_sampler;
using Four = Plan<int, 4>;
Four p({{0, 2}, {1, 3}}, {1, 0});
Four::World accepted{};
Work work;
auto digit = [](uint64_t attempt_id, std::size_t i) {
    uint64_t x = attempt_id * 0x9e3779b97f4a7c15ULL + i * 0xd1342543de82ef95ULL;
    return int((x >> 32) % 10);
};
auto ok = [](std::size_t q, const Four::Observed& x) {
    return q == 0 ? x[0] <= x[1] : (x[0] + x[1]) % 2 == 0;
};
for (uint64_t n = 0; n < 500; ++n) {
    auto result = p.attempt(n, accepted, digit, ok, work, 1'000);
    if (result == Outcome::exhausted) break;
    if (result == Outcome::accepted) { /* consume full accepted state */ }
}
\`\`\`

The QA compares 360,000 fixed attempts bit-for-bit between eager and
out-of-order lazy predicates, then checks false predicates, missing work,
empty supports, an empty predicate list, and invalid schedules. At fixed
attempt count every accepted state must remain identical. When the total
draw budget is fixed instead, the lazy mode can try more attempts; this is
a different experiment and may use more total CPU. Prior independence is
a caller contract for a stochastic inference model, not checked by the class.

\`\`\`sh
g++ -std=gnu++23 -Wall -Wextra test.cpp -o test
./test | cmp - QA.txt
\`\`\`

Study use: the separately staged AHC045 artificial solver uses an earlier
whole-state callback under the complete-support contract. On 208×8192
matched synthetic trials it preserved all 316,782 accepted assignments; the
specific AHC study's draw and speed evidence is not a speed claim for every
value type or for the checked callback API above. No independently scored
rank improvement; do not replace the production sampler based on the QA.
