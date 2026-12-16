#define AHC017_NO_MAIN 1
#include "engine-receiver-upper-shadow.cpp"
constexpr int L=15;
using Mat=std::array<std::array<int,L>,L>;
Mat full(const Graph& g,const std::vector<int>& label){
    Mat ds{};
    for(int a=0;a<g.n;++a)for(int b=0;b<g.n;++b)ds[a][b]=a==b?0:INF_D;
    for(int i=0;i<g.m;++i)if(!label[i]){
        auto e=g.e[i];ds[e.a][e.b]=ds[e.b][e.a]=std::min(ds[e.a][e.b],e.w);
    }
    for(int k=0;k<g.n;++k)for(int a=0;a<g.n;++a)for(int b=0;b<g.n;++b)
        ds[a][b]=std::min(ds[a][b],ds[a][k]+ds[k][b]);
    return ds;
}
I64 brute(const I64 x[][8],int n,int mask){
    if(!mask)return 0;
    if(n==0)return recvupper17::bad;
    const I64 result=brute(x,n-1,mask);
    I64 now=result;
    for(int v=mask;v;v=(v-1)&mask)
        if(x[n-1][v]<recvupper17::bad)now=std::min(now,x[n-1][v]+brute(x,n-1,v^mask));
    return now;
}
int main(){
    std::mt19937 rng(276123991);
    int cap_tests=0,cut_cases=0,neutral=0;
    for(int it=0;it<550;++it){
        Roads r;r.n=7+rng()%8;r.d=3;r.k=r.n;
        for(int i=0;i<r.n;++i)r.e.push_back({i,(i+1)%r.n,2+int(rng()%100)});
        for(int j=0;j<r.n+5;++j){
            const int a=rng()%r.n,b=(a+2+rng()%(r.n-2))%r.n;
            r.e.push_back({a,b,2+int(rng()%55)});
        }
        r.m=r.e.size();Graph g(r);
        for(int round=0;round<26;++round){
            std::vector<int> removed(r.m);
            std::vector<int> add;
            for(int i=r.n;i<r.m;++i)removed[i]=rng()%9==0;
            const int root=rng()%g.n;
            Distances sys(g,removed);Tree old;assert(sys.initialize(old,root,1));
            for(int size=2+rng()%2;int(add.size())<size;){
                const int e=rng()%r.m;
                if(removed[e]||std::find(add.begin(),add.end(),e)!=add.end())continue;
                add.push_back(e);removed[e]=1;
            }
            const auto after=full(g,removed);
            if(std::any_of(after[root].begin(),after[root].begin()+r.n,[](int v){return v>=INF_D;})){
                ++cut_cases;continue;
            }
            I64 upper=0,real=0;
            for(int e:add){
                const auto ed=g.e[e];
                const int v=old.parent[ed.a]==e?ed.a:old.parent[ed.b]==e?ed.b:-1;
                if(v>=0)upper+=I64(old.tout[v]-old.tin[v])*std::max(0,after[ed.a][ed.b]-ed.w);
            }
            for(int v=0;v<r.n;++v)real+=after[root][v]-old.dist[v];
            assert(real>=0&&real<=upper);neutral+=!real;++cap_tests;
        }
    }
    for(int t=0;t<18000;++t){
        const int n=1+rng()%7;const int full=(1<<(1+rng()%3))-1;
        I64 x[8][8]{};
        for(int i=0;i<n;++i)for(int j=1;j<=full;++j)x[i][j]=rng()%8==0?recvupper17::bad:rng()%201;
        assert(brute(x,n,full)==recvupper17::min_assign(x,n,full));
    }
    std::cout<<cap_tests<<" upper bounds versus complete Floyd, "<<cut_cases
             <<" disconnected thrown out, "<<neutral<<" exactly neutral; 18000 brute allocations matched\n";
}
