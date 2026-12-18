#include "library/prefix_partition.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>
#include <climits>

int main(){
    {
        ahc::PrefixPartition<int,3> p(4,0);
        int called=0;
        p.advance(std::array{0,1,1,2},[&](int state,std::size_t label){++called;return state-int(label);});
        assert(called==3&&p.groups()==3&&p.group_of(1)==p.group_of(2));
        const auto before=p.group_of(3);
        try{
            p.advance(std::array{0,0,0,-1},[](int state,std::size_t){return state;});
            assert(!"invalid label");
        }catch(const std::out_of_range&){}
        try{
            p.advance(std::array{0,0},[](int state,std::size_t){return state;});
            assert(!"label count");
        }catch(const std::invalid_argument&){}
        assert(p.at(3)==-2&&p.group_of(3)==before);
        try{
            p.advance(std::array{0,1,1,2},[](int state,std::size_t q){
                if(q==2)throw std::runtime_error("test");
                return state-8;
            });
            assert(!"callback");
        }catch(const std::runtime_error&){}
        assert(p.at(0)==0&&p.at(3)==-2&&p.group_of(3)==before);
        p.advance(std::array{2,0,1,1},[](int,std::size_t){return 7;});
        assert(p.at(1)==p.at(2)&&p.group_of(1)!=p.group_of(2));
    }
    {
        ahc::PrefixPartition<uint64_t,2> p(0,0);
        p.advance(std::vector<int>{},[](uint64_t x,std::size_t){return x;});
        assert(p.size()==0&&p.groups()==0);
    }
    {
        ahc::PrefixPartition<int,3> p(6,1);
        std::array<int,6> prev{1,1,1,1,1,1};
        for(int t=0;t<140000;++t){
            std::array<int,6> q{};
            for(int i=0;i<6;++i)q[i]=(t+i/2)%3;
            p.advance(q,[](int a,std::size_t b){return (11*a+int(b))%87943;});
            for(int i=0;i<6;++i){
                prev[i]=(11*prev[i]+q[i])%87943;
                assert(p.at(i)==prev[i]);
            }
            assert(p.groups()==3);
        }
    }
    std::mt19937 r(28743);
    uint64_t checked=0,groups=0,calls=0;
    for(int k=0;k<12000;++k){
        int n=1+r()%96;ahc::PrefixPartition<uint64_t,7> p(n,0x68140a9720D2B0uLL);
        std::vector<uint64_t> prev(n,0x68140a9720D2B0uLL);
        std::vector<uint8_t> q(n);
        for(int t=0;t<24;++t){
            for(int i=0;i<n;++i)q[i]=r()%7;
            for(int i=1;i<n;i+=2)q[i]=q[i-1];
            const auto fn=[&](uint64_t s,std::size_t x){++calls;return (s^((x+7)*561u))*1099511628211ull;};
            p.advance(q,fn);
            for(int i=0;i<n;++i){
                prev[i]=(prev[i]^((q[i]+7)*561u))*1099511628211ull;
                assert(p.at(i)==prev[i]);++checked;
            }
            for(int i=1;i<n;i+=2)assert(p.group_of(i)==p.group_of(i-1));
            groups+=p.groups();
        }
    }
    assert(checked>10000000&&groups==calls);
    std::cout<<"states "<<checked<<" exact prefix classes "<<groups<<" generation wrap and rejection verified\n";
}
