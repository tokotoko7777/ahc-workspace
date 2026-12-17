#include "../library/merge-insertion-order.hpp"
#include <iostream>
int main(){
    const int a[]={4,4,1,5,2};
    const auto o=ahc::merge_insertion_order(5,[&](int i,int j){return (a[i]>a[j])-(a[i]<a[j]);});
    for(int i:o.ids) std::cout<<i<<' '; // 2 4 0 1 3
    std::cout<<"\n";
    assert(o.compare(0,1)==0 && o.compare(2,3)==-1);
    assert(o.calls<=ahc::merge_insertion_bound(5));
}
