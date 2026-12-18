#pragma GCC optimize("O3")
#include "monotone_predecessor_skyline.hpp"
#include "monotone_stock_dynamic.hpp"
#include <cassert>
int main(){
    monotone_predecessors::Skyline<128> frontier;
    frontier.seed(1,8);frontier.append(2,8);frontier.append(4,12);
    auto b=frontier.best([](int phase){return phase<=2?5:1;});
    assert(b.predecessor==1&&b.value==13);
    int stock[128]{},slots[128]{};
    stock[3]=2;slots[1]=1;
    monotone_stock_dynamic::Row<128> s;
    assert(s.build(8,stock,slots)==6);
    assert(s.lost_date(1)==3&&s.benefit(2)==6);
    assert(s.change(2,1)==12&&s.benefit(1)==0);
    assert(s.change(1,-1)==6);
}
