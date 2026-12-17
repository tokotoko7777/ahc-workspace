#include <array>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include "region_mst_fast.hpp"
int main() {
    std::array<int,6> x{0,100,200,1,101,201};
    std::array<int,3> sizes{2,2,2};
    auto weight=[&](int a,int b){return std::abs(x[a]-x[b]);};
    auto m=quota_region::subset_msts_half(x.size(),weight);
    auto plan=quota_region::exact_masks_fast(x.size(),sizes,m);
    assert(plan.score==3); // {0,3}, {1,4}, {2,5}.
    auto only_given_order=quota_region::ordered(sizes,[&](int begin,int length){
        return m[((1u<<length)-1)<<begin];
    });
    assert(only_given_order.score==399);
    std::cout<<plan.score<<" vs "<<only_given_order.score<<" in the given order\n";
}
