#pragma GCC optimize("O3")
#include "../library/stable_topk_float.hpp"
#include <iostream>
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    float d[]{4.25f,1.0f,2.0f,1.0f,2.5f};
    int ids[3];
    ahc_stable_prefix::nearest<8>(5,0,3,[&](int i){return d[i];},ids);
    std::cout<<ids[0]<<' '<<ids[1]<<' '<<ids[2]<<'\n'; // 0 1 3: force #0, then tied neighbours.
    ahc_stable_prefix::nearest<8>(5,-1,3,[&](int i){return d[i];},ids);
    std::cout<<ids[0]<<' '<<ids[1]<<' '<<ids[2]<<'\n'; // 1 3 2: plain top three.
}
