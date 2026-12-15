#pragma once
// Draft for ordered, complete, non-crossing paired operations.
// Gap names are opaque. zero is the gap before all operations.
// next_close(g) returns the gap immediately AFTER the operation paired with
// the next operation after g, or zero if g is the last gap.
// The visitor may not change that mapping during enumeration.
namespace ahc_proposal {
template<class Gap,class Jump,class Visit>
inline int for_each_equal_stack_gap(Gap from,Jump next_close,Visit visit) {
    Gap g=from;
    int size=0;
    do {
        visit(g);
        ++size;
        g=next_close(g);
    } while(g!=from);
    return size;
}
} // namespace ahc_proposal
