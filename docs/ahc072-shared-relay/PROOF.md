# Reusable relay certificates and fixed packet shortest path

The local test fixes a complete old output, the begin/end of each participating packet, and the three packet identities as ordered color sequences. A service may change how its whole packet travels, but cannot choose a new cargo, pick up a stationary slime, or land on an intermediate nest that would emit any packet color. The final nest must emit exactly the colors required by the ordered endpoint. Leaving a start nest can expose and return stationary bottom colors; that process occurs **after** choosing and performing the first jump, so the first departure uses the unnormalized height. Any intermediate base tower is stable after normalization; when its packet departs its original content is unchanged.

Thus a service's base board after its first departure is immutable. A shortest-path state consists of floor position, packet orientation, and whether any departure from the enhanced station used the newly accessible maximum range. The explicit start node is distinct from a later return to the same position, since initial support can be higher before returning colors at its original nest. Every edge checks all crossed floor cells and the pre-return landing bound of eight. Each legal edge flips the packet. Accept only when the final complete tower matches the specified target, including which top suffix returned. Check every other cell against the immutable base; each encoded best route was replayed back against the complete specification. The unit test additionally compares this compression with independent full ordered-board path enumeration on 201 random small boards and explicit incompatible-order and landing/departure cases.

A proposed relay positions one top slime from a non-nest donor on a non-nest floor station with stable base height one or two. Both operations, setup and teardown, must pass real move checks. The donor is never an endpoint in the old span, in the replacement during occupation, or in the protected retained commands. The station may be traversed by original packet movements but has identical base at each service boundary, and no retained inter-service operation may depart or land there. For a relay episode its old board at every service boundary is compared to the new board shifted by **that single explicit donor-to-relay transfer**, not just the two local towers or counts. The packet always leaves the enlarged relay base untouched. Undoing the transfer uses the upper single slime, so the complete ordered board and per-color home counts rejoin the old suffix after two extra operations in total. The independent Python replay independently checks the literal commands and entry/exit states, per-color returned counts, footprint of the unsuppressed old actions, no donor use, and actual boosted departures.

The exact interval partition over three service indices compares no relay, multiple independent single-service episodes, two services in one episode plus a separate optimized individual episode when they are disjoint, and the three-service episode. A two-service episode can straddle a third if that third keeps its original optimized route geometry and remains legal under ordinary station occupancy, with source hold count recomputed. A treatment-only three-service episode requires all three to attain a shorter path than no relay and traverse one actual newly enabled relay departure. Paying two setup/undo operations solely to change transport unrelated to the relay does not count as a treatment gain. Noneligible and failed proposals still leave the preceding best complete solution and remain in aggregate comparisons.

## Synthetic witness

Three floor arms meet at the central station:

```text
             C
             a
D E d      [e] b ... A
             c
             B
```

Distances in the checked board place each cargo's destination three cells out on another arm. With just e at the center, each delivery takes an approach, a two-cell outgoing jump, and a final step (3). Moving d onto e increases the outgoing leap to three, saving one move each, but adds one setup and one teardown. One service 3→4, two 6→6, three 9→8. The separate complete puzzle then returns d and e in four identical finishing moves: controls all have 13, shared three has 12. See the [fixture](examples/input.txt), [old commands](examples/original.out), [shared commands](examples/new.3), and [literal audit](examples/audit.txt).
