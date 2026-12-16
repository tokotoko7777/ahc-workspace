#define AHC017_NO_MAIN 1
#define AHC017_COUNTERFACTUAL 1
#define AHC017_FRONTIER_LIVE 0
#define AHC017_RECEIVER_EXACT 0
#include "engine-counterfactual.cpp"

int main(){
    constexpr int U=13,H=1000000;
    std::mt19937 rng(6770199);
    int cases=0,cuts=0,absent=0;
    for(int test=0;test<550;++test){
        Roads r;r.n=3+rng()%11;r.d=5;
        for(int i=0;i+1<r.n;++i)r.e.push_back({i,i+1,1+int(rng()%91)});
        for(int i=0;i<r.n+int(rng()%r.n);++i){
            const int a=rng()%r.n,b=(a+1+rng()%(r.n-1))%r.n;
            r.e.push_back({a,b,1+int(rng()%91)});
        }
        r.m=r.e.size();r.k=(r.m+r.d-1)/r.d+1;
        Graph g(r);std::vector<int> x(r.m,-1);
        Distances sys(g,x);
        const int s=rng()%r.n;
        Tree old;assert(sys.initialize(old,s,0));
        for(int e=0;e<r.m;++e){
            x[e]=0;
            ::Patch z;UpdateStats log;
            sparse17::ledger(sys,old,0,-1,e,z,log);
            int d[U][U];for(int a=0;a<r.n;++a)for(int b=0;b<r.n;++b)d[a][b]=a==b?0:H;
            for(int k=0;k<r.m;++k)if(k!=e){
                const auto q=r.e[k];d[q.a][q.b]=d[q.b][q.a]=std::min(d[q.a][q.b],q.w);
            }
            for(int k=0;k<r.n;++k)for(int a=0;a<r.n;++a)for(int b=0;b<r.n;++b)
                d[a][b]=std::min(d[a][b],d[a][k]+d[k][b]);
            bool yes=true;I64 sum=0;
            for(int a=0;a<r.n;++a){yes&=d[s][a]<H;sum+=d[s][a];}
            assert(yes==z.connected);
            if(yes)assert(sum==z.sum);
            auto q=g.e[e];
            if(old.parent[q.a]!=e&&old.parent[q.b]!=e){
                assert(!z.changed&&z.connected&&old.sum==z.sum);++absent;
            }
            x[e]=-1;cuts+=!yes;++cases;
        }
    }
    std::cout<<cases<<" pristine-graph edge closure comparisons; "<<cuts<<" true cuts, "<<absent<<" safely absent from tree\n";
}
