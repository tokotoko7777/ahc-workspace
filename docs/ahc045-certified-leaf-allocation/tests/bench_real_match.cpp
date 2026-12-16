#pragma GCC optimize("O3")
#include "../proposal/optional_weight_matching.hpp"
#include <iostream>
#include <ctime>
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int count;std::cin>>count;
    double tt[2]={};int same=0,matches=0,active=0;
    for(int t=0;t<count;++t){
        int nl,nr,m;std::cin>>nl>>nr>>m;
        std::vector<ahc045_match::Edge> e(m);
        for(auto& a:e)std::cin>>a.l>>a.r>>a.w;
        active+=m;
        for(int c=0;c<80;++c){
            std::vector<int> r[2];std::int64_t w[2]={};
            for(int i:{c&1,1-(c&1)}){
                auto start=std::clock();
                r[i]=ahc045_match::solve(nl,nr,e,bool(i));
                tt[i]+=double(std::clock()-start)/CLOCKS_PER_SEC;
                for(int k:r[i])w[i]+=e[k].w;
            }
            assert(w[0]==w[1]);
            if(c==0){same+=(r[0]==r[1]);matches+=r[1].size();}
        }
    }
    std::cout<<"tables="<<count<<" arcs="<<active<<" chosen="<<matches<<" labeled_same="<<same
             <<" exact_total_comparisons="<<count*80<<" cpu_dense="<<tt[0]<<" cpu_split="<<tt[1]<<'\n';
}
