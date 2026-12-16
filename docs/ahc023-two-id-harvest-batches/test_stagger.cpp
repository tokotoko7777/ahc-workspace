#pragma GCC optimize("O3")
#include "harvest_stagger.hpp"
#include <random>
#include <iostream>
using namespace std;
int main(){
    using namespace ahc_harvest;
    mt19937 rng(311257);
    int trials=0;
    for(int rep=0;rep<8900;++rep){
        const int N=1+rng()%7,D=2+rng()%6,M=1<<N,deadline=rng()%D;
        const unsigned mask=rng()%M,must=rng()%M;
        vector<StaggerDay>a(D);
        for(auto& r:a){
            r.eligible=rng()%M;r.value.fill(-1);r.value[0]=0;
            for(int q=1;q<M;++q)if(rng()%3)r.value[q]=1+rng()%80;
            unsigned earlier=0;
            vector<int> perm(N);iota(perm.begin(),perm.end(),0);shuffle(perm.begin(),perm.end(),rng);
            for(int j:perm){r.require[j]=rng()&earlier;earlier|=1u<<j;}
        }
        int known=-1;int assigned[LANES];fill_n(assigned,N,-1);
        auto dfs=[&](auto&& self,int v)->void{
            if(v==N){
                unsigned today[MAXTIMES]{};
                for(int j=0;j<N;++j)if((mask>>j)&1)today[assigned[j]]|=1u<<j;
                int total=0;unsigned closed=mask;
                for(int d=0;d<D;++d){
                    if(a[d].value[today[d]]<0)return;
                    total+=a[d].value[today[d]];closed^=today[d];
                    if(d==deadline&&(closed&must))return;
                    for(int j=0;j<N;++j)if(today[d]>>j&1)
                        if(a[d].require[j]&closed)return;
                }
                known=max(known,total);return;
            }
            if(!(mask>>v&1)){self(self,v+1);return;}
            for(int d=0;d<D;++d)if(a[d].eligible>>v&1)assigned[v]=d,self(self,v+1);
        };
        dfs(dfs,0);
        auto out=stagger(a,N,mask,deadline,must,[]{return false;});
        assert(out.value==known);
        if(known>=0){
            int check=0;unsigned seen=0;
            for(int j=0;j<D;++j){
                const unsigned v=out.today[j];seen|=v;
                assert((v&~a[j].eligible)==0&&a[j].value[v]>=0);
                for(int k=0;k<N;++k)if(v>>k&1)assert((a[j].require[k]&mask&~seen)==0);
                if(j==deadline)assert(!(mask&must&~seen));
                check+=a[j].value[v];
            }
            assert(seen==mask&&check==known);
        }
        ++trials;
    }
    cout<<"stagger dates subset and deadline "<<trials<<" exact\n";
}
