# Update one harvest area's optimum without a full dated scan

For one fixed harvest day, threshold matching is chronological.
Write spare(s) for the number of active slots left after serving
crops with deadline s. Adding a slot at p raises spare by one
on [p, first-missed(p)), then serves one formerly missed crop,
after which all other spare counts are unchanged. Removing an
existing slot at p lowers spare on [p, first-zero-spare(p)), then
loses one previously served crop; after that it again agrees.
If no such crop exists, update the remaining suffix only.
Maintain the range additions and first zero with a lazy minimum
tree, and missed multiplicities/successor dates with bitsets.
The true optimum changes by only the one crop's weight, so update
it directly. Range bounds and counts, not points, use signed int;
points use int64. Preserve the same-scope single-slot counterfactual
by querying the old miss successor and the one hypothetical loss.

Validate all small stock and legal slot configurations and random
rolling single updates, including no-hit tails and dates 63/64,
then exact integrated simulation and fixed-work old comparisons.
In the whole calendar defer only total accumulation to refresh;
row states update at each individual slot edit, so multiple
reallocations sharing a date are exact, not summed old marginals.
No compilation pragma beyond program O3, GNU C++23 requirement,
no CPU instruction switches. Research proposal only until the
archived fixed-work and matched same-time gates; no protected data.
