#pragma GCC optimize("O3")
#include <iostream>
#include <vector>
#include <numeric>
#include <cstdint>
#include <algorithm>
int main() {
    int k;if(!(std::cin>>k)||k<1||k>(1<<20))return 1;
    std::vector<int> a(60);
    for(auto& x:a)if(!(std::cin>>x)||x<1||x>(1<<20))return 1;
    std::string extra;if(std::cin>>extra)return 1;
    k=std::min(k,std::accumulate(a.begin(),a.end(),0));
    std::vector<std::uint64_t> ways(k+1);
    ways[0]=1;int high=0;
    for(int x:a) if(x<=k){
        high=std::min(high+x,k);
        for(int j=high;j>=x;--j)ways[j]+=ways[j-x];
    }
    std::cout<<std::accumulate(ways.begin(),ways.end(),std::uint64_t(0))<<'\n';
}
