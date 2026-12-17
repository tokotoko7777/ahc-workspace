#define AHC017_NO_MAIN
#include "kernel.cpp"
#include <iomanip>
using namespace std;
using Bits=unsigned;
struct Independent {
    const Roads& r;
    vector<int> d;
    explicit Independent(const Roads& r):r(r),d(r.n){}
    bool run(const vector<int>& x,int day,int source,int a=-1,int b=-1){
        fill(d.begin(),d.end(),INF_D);
        priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> q;
        q.emplace(0,source);d[source]=0;
        while(!q.empty()){
            const auto [v,u]=q.top();q.pop();
            if(v!=d[u])continue;
            for(auto [j,e]:r.adj[u])if(x[e]!=day&&e!=a&&e!=b&&d[j]>v+r.e[e].w)
                d[j]=v+r.e[e].w,q.emplace(d[j],j);
        }
        return none_of(d.begin(),d.end(),[](int v){return v==INF_D;});
    }
};
struct Test {
    envelope17::Kernel p;
    sparse17::Patch a,b;
    long long tests=0,finite=0,exact=0,early_zero=0,cut=0,not_cert=0,old_children=0,skipped_nonparent=0;
    void run(Roads& r,vector<int>& dates,int day,vector<int> sources,int rounds,mt19937_64& rng) {
        const Graph g(r);
        Distances sys(g,dates);
        Independent ref(r);
        const auto hash=dates;
        vector<int> open;
        for(int e=0;e<g.m;e++)if(dates[e]!=day)open.push_back(e);
        if(open.size()<2)return;
        for(int s:sources){
            Tree t;
            if(!sys.initialize(t,s,day))continue;
            assert(ref.run(dates,day,s));
            assert(equal(ref.d.begin(),ref.d.end(),t.dist));
            for(int j=0;j<rounds;j++){
                auto u=open[rng()%open.size()],v=open[rng()%open.size()];
                if(u==v)continue;
                ++tests;
                p.single(sys,t,dates,day,u,a);
                p.single(sys,t,dates,day,v,b);
                bool ok=ref.run(dates,day,s,u);
                assert(ok==a.ok);
                for(int i=0;i<r.n;i++)assert((envelope17::View{t,a}.distance(i)==ref.d[i]));
                ok=ref.run(dates,day,s,v);
                assert(ok==b.ok);
                for(int i=0;i<r.n;i++)assert((envelope17::View{t,b}.distance(i)==ref.d[i]));
                ok=ref.run(dates,day,s,u,v);
                const auto ans=p.evaluate(sys,t,dates,day,u,v,a,b);
                assert(ok==ans.connected);
                if(ok)assert(accumulate(ref.d.begin(),ref.d.end(),0LL)==ans.total);
                else ++cut;
                assert(dates==hash);
                if(!a.ok||!b.ok)continue;
                vector<int> h(r.n);
                for(int i=0;i<r.n;i++){
                    h[i]=max(envelope17::View{t,a}.distance(i),envelope17::View{t,b}.distance(i));
                    assert(h[i]<=ref.d[i]);
                }
                bool tight=true;
                for(int i=0;i<r.n;i++){
                    if(i==s)continue;
                    bool incoming=false;
                    for(auto [to,e]:r.adj[i])if(e!=u&&e!=v&&dates[e]!=day)
                        incoming|=h[to]+r.e[e].w==h[i];
                    tight&=incoming;
                }
                assert(ans.certified==tight);
                assert(tight==(h==ref.d));
                exact+=tight;finite++;
                early_zero+=envelope17::child(g,t,u)<0&&envelope17::child(g,t,v)<0;
            }
        }
    }
};
int main(int argc,char** argv){
    mt19937_64 rng(1461511893034218427ULL);
    Test test;
    if(argc==1){
        for(int it=0;it<720;it++){
            Roads r;
            r.n=4+rng()%42;r.d=3;r.k=18;r.adj.resize(r.n);
            vector<int> dates;
            auto add=[&](int a,int b,int day){
                const int id=r.e.size(),w=1+rng()%(it%2?45:5);
                r.e.push_back({a,b,w});
                r.adj[a].emplace_back(b,id);r.adj[b].emplace_back(a,id);dates.push_back(day);
            };
            for(int i=0;i<r.n;i++)add(i,(i+1)%r.n,1+rng()%2);
            int n=rng()%(3*r.n);
            while(n--){int a=rng()%r.n,b=rng()%r.n;if(a!=b)add(a,b,rng()%3);}
            r.m=r.e.size();
            test.run(r,dates,0,{int(rng()%r.n),int(rng()%r.n)},35,rng);
        }
    }else{
        Roads r;if(!r.read())return 1;
        vector<pair<int,int>> xy(r.n);
        for(auto& [a,b]:xy)cin>>a>>b;
        SparseGroupConflicts conflict(r.m);
        for(const auto& near:r.adj)
            for(int i=0;i<int(near.size());i++)for(int j=i+1;j<int(near.size());j++)
                conflict.add(near[i].second,near[j].second,10+50/(int(near.size())-1));
        auto [x,legal]=archived_warm(r,conflict);assert(legal);
        const auto sites=sparse17::balanced(xy);
        for(int d=0;d<r.d;d+=max(1,r.d/4)){
            vector<int> s;
            for(int i:{0,3,7,11,15,18})s.push_back(sites.source[i]);
            test.run(r,x,d,s,24,rng);
        }
    }
    const auto& s=test.p.stats;
    cout<<test.tests<<' '<<test.finite<<' '<<test.exact<<' '<<test.cut<<' '
        <<s.skip<<' '<<s.changed<<' '<<s.inspected<<' '<<s.scanned<<' '<<s.pair_calls<<' '<<s.single_touches<<'\n';
}
