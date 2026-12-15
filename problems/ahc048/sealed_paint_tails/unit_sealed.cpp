#pragma GCC optimize("O3")
#include "sealed_tails.hpp"
#include <iostream>
using namespace std;
using namespace split_reserve;

int main() {
    const int n=4,d=3000;
    vector<Color> tube={{0.,0.,0.},{1.,0.,0.}};
    Plan normal;normal.cells=2;normal.pours=2;
    normal.events={{1,0,-1,0},{1,2,-1,1},{2,0},{2,2}};
    normal.absolute=10001;
    vector<Color> target={{.5,0.,0.},{.5,0.,0.}};
    TailStats stat;
    auto a=finish_sealed_tails(normal,n,2,5,d,tube,target,Clock::time_point::max(),&stat);
    assert(a.absolute==1&&a.pours==2&&a.events.size()==5&&a.pairs==1&&stat.links==1);
    assert(a.events[2].type==4&&a.events[2].a==0&&a.events[2].b==4);
    auto f=finish_sealed_tails(normal,n,2,4,d,tube,target,Clock::time_point::max());
    assert(f.absolute==normal.absolute&&f.events.size()==4);
    vector<Color> different={{0.,0.,0.},{1.,0.,0.}};
    normal.absolute=1;
    auto g=finish_sealed_tails(normal,n,2,5,d,tube,different,Clock::time_point::max());
    assert(g.absolute==1&&g.events.size()==4&&g.pairs==0);
    Plan later;later.cells=2;later.pours=3;later.absolute=10001;
    later.events={{1,0,-1,0},{1,2,-1,1},{2,0},{1,0,-1,0},{2,0},{2,2}};
    vector<Color> more={{0.,0.,0.},{.5,0.,0.},{.5,0.,0.}};
    auto b=finish_sealed_tails(later,n,3,7,d,tube,more,Clock::time_point::max());
    assert(b.absolute==1&&b.events.size()==7&&b.pours==3);
    // Moving the merge before event 3 would consume a wrong first color and
    // change a well that still has a scheduled pour.
    assert(b.events[2].type==2&&b.events[3].type==1&&b.events[4].type==4);
    std::cout<<"Sealed-tail cases passed: color gain, action cap, harmful blend, not-yet-retired well.\n";
}
