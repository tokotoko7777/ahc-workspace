#include "../library/capacitated_batch.hpp"
#include <cassert>
#include <limits>
int main(){
    using namespace ahc_capacitated_batch;
    const double inf=std::numeric_limits<double>::infinity();
    auto z=solve(2,3,[&](int row,unsigned s) {
        if(!s)return inf;
        return double(row==0?(s^3):(s^4));
    });
    assert(z.value==0. && z.assigned[0]==3 && z.assigned[1]==4);
}
