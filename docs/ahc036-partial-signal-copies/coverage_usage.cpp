#include "coverage.hpp"
#include <cassert>
int main() {
    std::vector<int> walk{0,1,2,3,4,5};
    std::vector<int> a{0,1,4,5,2,3};
    coverage::Delta eval(6,walk,3);
    eval.prepare(a,2,4);
    eval.set(a,2,4);
    assert(eval.total()==3);
    std::vector<int> edited{0,1,2,3,4,5};
    eval.set(edited,2,4);
    assert(eval.total()==2);
}
