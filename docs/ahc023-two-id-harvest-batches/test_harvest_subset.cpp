#pragma GCC optimize("O3")
#include "harvest_subset.hpp"
#include <random>
#include <iostream>
using namespace std;
int main(){
    using namespace ahc_harvest;
    mt19937 rng(118705);
    int trials=0,g=0;
    for(int rep=0;rep<6500;++rep){
        const int N=1+rng()%7,D=2+rng()%6,M=1<<N;
        const unsigned mask=rng()%M;
        vector<Stage>a(D);
        for(auto& r:a){
            r.eligible=rng()%M;
            r.cap=rng()%(N+1);
            unsigned earlier=0;
            vector<int> perm(N);iota(perm.begin(),perm.end(),0);shuffle(perm.begin(),perm.end(),rng);
            for(int j:perm){r.require[j]=rng()&earlier;earlier|=1u<<j;}
            int w=1+rng()%20;
            for(int k=1;k<=r.cap;++k){r.value[k]=r.value[k-1]+w;w=max(1,w-int(rng()%4));}
        }
        int known=-1;int assigned[LANES];fill_n(assigned,N,-1);
        auto dfs=[&](auto&& self,int v)->void{
            if(v==N){
                int count[MAXTIMES]{};unsigned todo[MAXTIMES]{};
                for(int j=0;j<N;++j)if((mask>>j)&1){
                    const int d=assigned[j];++count[d];todo[d]|=1u<<j;
                }
                int total=0;unsigned closed=mask;
                for(int d=0;d<D;++d){
                    if(count[d]>a[d].cap)return;
                    total+=a[d].value[count[d]];closed^=todo[d];
                    for(int j=0;j<N;++j)if(todo[d]>>j&1)
                        if(a[d].require[j]&closed)return;
                }
                known=max(known,total);return;
            }
            if(!(mask>>v&1)){self(self,v+1);return;}
            for(int d=0;d<D;++d)if(a[d].eligible>>v&1)assigned[v]=d,self(self,v+1);
        };
        dfs(dfs,0);
        auto out=schedule(a,N,mask,[]{return false;});
        assert(out.value==known);
        if(out.value>=0){
            int check=0;unsigned seen=0;
            for(int j=0;j<D;++j){
                const unsigned v=out.today[j];seen|=v;
                const int count=std::popcount(v);
                assert(count<=a[j].cap&&(v&~a[j].eligible)==0);
                for(int k=0;k<N;++k)if(v>>k&1)assert((a[j].require[k]&mask&~seen)==0);
                check+=a[j].value[count];
            }
            assert(seen==mask&&check==known);
        }
        const auto h=greedy(a,N,mask);
        assert(h.value<=known);
        if(h.value==known)++g;
        ++trials;
    }
    cout<<"harvest subsets "<<trials<<" exact, greedy matched "<<g<<"\n";
}
