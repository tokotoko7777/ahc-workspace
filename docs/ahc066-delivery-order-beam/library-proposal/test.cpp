#pragma GCC optimize("O3")
#include "single-dictionary-tiling.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>
int main(){
    std::mt19937 random(66958172);
    for(int i=0;i<12000;++i){
        std::string s(random()%70,'_'),p(random()%11,'_');
        for(char& c:s)c="FRL"[random()%(i%3+1)];
        for(char& c:p)c="FRL"[random()%(i%3+1)];
        auto z=ahc::single_dictionary_tiling(s,p,'P');
        std::vector<int> dp(s.size()+1,s.size()+1);dp[0]=0;
        for(std::size_t j=0;j<s.size();++j){
            dp[j+1]=std::min(dp[j+1],dp[j]+1);
            if(p.size()>=2&&s.substr(j,p.size())==p)
               dp[j+p.size()]=std::min(dp[j+p.size()],dp[j]+1);
        }
        std::string back;for(char c:z)if(c=='P')back+=p;else back+=c;
        assert(back==s&&z.size()==std::size_t(dp.back()));
    }
    std::cout<<"12000 exact single-dictionary tilings\n";
}
