#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <cassert>
#include <span>
#include <vector>
namespace ahc_calendar_upper {
struct Crop {int start,harvest;};
class Upper {
    constexpr static int T=100;
    std::array<std::array<int,T+1>,T+1> u{};
public:
    Upper()=default;
    Upper(int days,std::span<const Crop> crops){
        assert(days<=T);
        std::array<std::array<unsigned char,T+1>,T+1> types{};
        for(auto [s,d]:crops){
            assert(1<=s&&s<d&&d<=days);types[d][s]=1;
        }
        for(int a=1;a<=days;++a)for(int b=a;b<=days;++b){
            int ans=u[a][b-1];
            for(int s=a;s<b;++s)if(types[b][s])
                ans=std::max(ans,u[a][s-1]+b-s+1);
            u[a][b]=ans;
        }
    }
    int relaxed(int a,int b)const{return a>b?0:u[a][b];}
};
}
