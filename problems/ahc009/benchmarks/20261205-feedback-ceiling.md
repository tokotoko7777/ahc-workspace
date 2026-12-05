# AHC009: score ceilings with extra position information

This is an offline diagnostic, not an AHC output strategy. In an imaginary relaxation, reveal the exact current position every h turns. At each reveal, choose a fixed word for that block. The relaxed solver can always ignore every reveal and play a legal fixed command string, so the maximum value here is an upper bound on the original fixed-string optimum for that input. The difference from the incumbent may reflect the value of information, not fixable solver loss.

The routine processes blocks backward. For each word, start with the next boundary's value at every cell. Apply the forgotten/moved transitions in reverse using the official first-arrival reward for a transition into the goal and no future reward after arrival. Share work over reverse word prefixes in a trie. Only after evaluating the whole block, maximize separately for each starting cell. With h=1, following a shortest path is optimal under full feedback. An independent long-double waiting-time DP for the d-th retained action checks the h=1 value on every input, where d is the shortest-path distance. For aligned schedules, a coarser boundary set contained in a finer one cannot give a higher bound. In particular h=8 is no higher than h=4; h=5 and h=8 do not have a general ordering.

## Official distributed inputs

| Quantity | Sum over 100 |
| --- | ---: |
| Archived legal incumbent | 7,497,190,512 |
| h=1 | 8,881,444,313 |
| h=4 | 8,809,880,615 |
| h=5 | 8,783,066,585 |

Median h=5 gap: 9,806,646.5; minimum 2,477,538; maximum 39,754,208. Estimated gap correlates with forget probability on these inputs (Pearson 0.741), much more than with shortest-path distance (−0.022). This is exploratory, not evidence that distance never matters or that targeting a particular probability range improves the solver. This does not identify the historical judging inputs, change the incumbent, or establish any comparison with first place.

## Reproduction

From `problems/ahc009` on the work branch:

```sh
g++ -std=gnu++23 feedback-ceiling.cpp -o ceiling
python3 feedback-ceiling-table.py ./ceiling /path/to/official/in \
  benchmarks/official-distinct-packed-best-actions.tsv > /tmp/ahc009-ceilings.tsv
./ceiling 8 < /path/to/official/in/0000.txt
```

The driver independently checks the SHA-256 hashes of all 100 inputs and archived action strings before comparing. The C++ program adds a conservative 0.001 scaled-score margin before rounding the numerical bounds. Neither the tool nor the diagnostic case identities are used by the submission solver. The objective is from the [official task](https://atcoder.jp/contests/ahc009/tasks/ahc009_a).
