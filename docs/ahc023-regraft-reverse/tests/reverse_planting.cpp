#pragma GCC optimize("O3")
#include "../library/reverse_planting.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <random>
#include <functional>
using namespace std;
using namespace ahc_reverse_plant;
using Graph=vector<vector<int>>;
bool simulate(const Graph& graph,int root,int T,const vector<Job>& jobs,const vector<int>& p){
    int n=graph.size();unsigned occ=0;
    auto access=[&](int v,unsigned closed){
        if(closed>>root&1)return false;
        unsigned seen=1u<<root,q=seen;
        while(q){
            int x=__builtin_ctz(q);q&=q-1;if(x==v)return true;
            for(int y:graph[x])if(!((closed|seen)>>y&1)){
                seen|=1u<<y;q|=1u<<y;
            }
        }
        return false;
    };
    for(int d=1;d<=T;++d){
        vector<int> start,end;
        for(int j=0;j<int(jobs.size());++j){
            if(p[j]==d)start.push_back(j);
            if(jobs[j].harvest==d)end.push_back(j);
        }
        auto permute=[&](const vector<int>& list,bool plant,unsigned current,auto&& self,unsigned used)->int{
            if(used==(1u<<list.size())-1)return int(current);
            for(int k=0;k<int(list.size());++k)if(!(used>>k&1)){
                const unsigned v=jobs[list[k]].vertex,b=1u<<v;
                if(bool(current&b)==plant)continue;
                if(!access(v,current&~b))continue;
                const int r=self(list,plant,current^b,self,used|(1u<<k));
                if(r>=0)return r;
            }
            return -1;
        };
        const int plant=permute(start,true,occ,permute,0);
        if(plant<0)return false;
        const int harvest=permute(end,false,plant,permute,0);
        if(harvest<0)return false;
        occ=harvest;
    }
    return occ==0;
}
int main(){
    mt19937 rng(853396);
    int64_t enumeration=0,legalCalendars=0;
    int cases=0,legal=0;
    for(int i=0;i<8400;++i){
        const int n=2+rng()%7,T=3+rng()%5,N=rng()%7,root=rng()%n;
        Graph g(n);
        auto edge=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
        for(int j=1;j<n;++j){
            if(rng()%8)edge(j,rng()%j);
            for(int x=0;x<j;++x)if(rng()%8==0)edge(j,x);
        }
        vector<Job> jobs;
        for(int j=0;j<N;++j){
            const int d=2+rng()%(T-1),s=1+rng()%(d-1);
            jobs.push_back({int(rng()%n),s,d});
        }
        vector<int> pos(N),best(N);bool source=false;
        auto gen=[&](int j,auto&& self)->void{
            if(j<N){for(pos[j]=1;pos[j]<=jobs[j].latest;++pos[j])self(j+1,self);return;}
            ++enumeration;
            // Independently reject overlap on the same cell even when a
            // permutation of anonymous occupied cells could obscure its ID.
            for(int q=0;q<N;++q)for(int k=0;k<q;++k)
                if(jobs[q].vertex==jobs[k].vertex && max(pos[q],pos[k])<=min(jobs[q].harvest,jobs[k].harvest))return;
            if(simulate(g,root,T,jobs,pos)){
                source=true;++legalCalendars;
                for(int k=0;k<N;++k)best[k]=max(best[k],pos[k]);
            }
        };
        gen(0,gen);
        const auto r=solve(g,root,T,jobs);
        assert(source==r.feasible);
        if(source){
            assert(best==r.planted);
            assert(simulate(g,root,T,jobs,r.planted));
            ++legal;
        }
        ++cases;
    }
    cout<<cases<<" instances; "<<enumeration<<" calendars, "<<legalCalendars
        <<" legal calendars; "<<legal<<" componentwise latest exact states\n";
}
