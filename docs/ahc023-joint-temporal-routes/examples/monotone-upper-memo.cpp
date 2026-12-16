#include "../library/monotone-upper-memo.hpp"
#include <array>
#include <cassert>
int main() {
    using M=ahc::MonotoneUpperMemo<1>;
    M memo;
    std::array<M::Word,1> available{0b0111};
    // In this larger problem the caller solved a maximization with optimum 12.
    memo.record(available,{},M::Restrictions{0b0010},12);
    available[0]=0b0101;
    // Reject a strict improvement over 12 after losing another option.
    assert(memo.proves_at_most(available,{},M::Restrictions{0b0110},12));
    std::array<int,1> own{3}; // newly available option 3
    assert(!memo.proves_at_most(available,own,M::Restrictions{0b0110},12));
}
