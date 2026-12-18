#include "fixed-core-mst.hpp"
#include <array>
#include <cassert>
#include <cstdlib>
int main(){
    constexpr std::array ids{100,4,9,5};
    constexpr std::array coord{0,9,2,7};
    auto index=fixed_core_mst::Kernel<int>::make(ids,2,
        [&](int u,int v){return std::abs(coord[u]-coord[v]);},[]{return false;});
    assert(index);
    auto table=index->tables([]{return false;});
    auto t=index->retrieve(table,0b11); // include both optional vertices
    assert(t.value==9 && t.edges.size()==3);
}
