#pragma GCC optimize("O3")
#include "../library/ordinal_interval_dag.hpp"
#include <cassert>
int main(){
    float lo[]={15,3,10},hi[]={20,40,17};
    const std::pair<int,int> walk[]={{0,1},{1,2}};
    assert(ahc_ordinal_intervals::tighten(lo,hi,walk));
    assert(lo[0]==15&&lo[1]==11&&hi[2]==17&&hi[1]==19);
}
