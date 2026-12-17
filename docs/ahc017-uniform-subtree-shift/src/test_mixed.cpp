#define AHC017_NO_MAIN
#define AHC017_SHIFT_RUNTIME
#define AHC017_FIXED_PROPOSALS 2300
#include "mixed.cpp"
#include <fstream>
#include <iomanip>
using namespace std;
struct Ref {
    const Roads& r;
    vector<int> d;
    explicit Ref(const Roads& g):r(g),d(r.n){}
    void run(const vector<int>& dates,int day,int src){
        priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> pq;
        fill(d.begin(),d.end(),INF_D);d[src]=0;pq.emplace(0,src);
        while(!pq.empty()){
            auto [val,u]=pq.top();pq.pop();
            if(val!=d[u])continue;
            for(auto [v,e]:r.adj[u])if(dates[e]!=day&&val+r.e[e].w<d[v]){
                d[v]=val+r.e[e].w;pq.emplace(d[v],v);
            }
        }
    }
};
struct Count {
    long long checked=0, full=0, pop_ref=0, pop_shift=0, not_parent=0, observed_unreachable=0;
    long long maxdiff=0,mismatched_dist=0,mismatched_parent=0,mismatched_vertices=0,mismatched_other=0;
    unsigned long long digest=121519387ULL;
};
static void trials(Roads& r,vector<int>& x,int nr,int nd,int n_e,bool exhaustive,mt19937_64& rng,Count& stat){
    Graph g(r);Distances dist(g,x);Ref ref(r);
    for(int k=0;k<nd;k++){
        int day=k*g.d/nd;
        vector<int> edges,closed;
        for(int e=0;e<r.m;e++)(x[e]!=day?edges:closed).push_back(e);
        if(edges.empty()||closed.empty())continue;
        for(int u=0;u<nr;u++){
            const int s=rng()%g.n;
            Tree t;
            if(!dist.initialize(t,s,day))continue;
            if(exhaustive){ref.run(x,day,s);assert(equal(ref.d.begin(),ref.d.end(),t.dist));}
            for(int j=0;j<n_e;j++){
                const int e=edges[rng()%edges.size()];
                const int before=x[e], open=closed[rng()%closed.size()];x[e]=day;x[open]=-1;
                const auto edge=g.e[e];
                const bool used=t.parent[edge.a]==e||t.parent[edge.b]==e;
                stat.not_parent+=!used;
                ::Patch a,b;
                UpdateStats p,q;
                sparse17::ledger_reference(dist,t,day,open,e,a,p);
                sparse17::ledger_shift(dist,t,day,open,e,b,q);
                stat.pop_ref+=p.pops;stat.pop_shift+=q.pops;stat.checked++;
                stat.mismatched_other+=a.sum!=b.sum||a.connected!=b.connected||a.changed!=b.changed;
                if(a.changed&&b.changed){
                    bool diff=false,par=false;
                    for(int v=0;v<g.n;v++){
                        const long long error=abs(a.dist[v]-b.dist[v]);
                        stat.maxdiff=max(stat.maxdiff,error);diff|=error!=0;
                        par|=a.parent[v]!=b.parent[v];
                        stat.mismatched_vertices+=a.parent[v]!=b.parent[v];
                    }
                    stat.mismatched_dist+=diff;stat.mismatched_parent+=par;
                }
                if(exhaustive||stat.checked%29==1){
                    ref.run(x,day,s);
                    assert(b.connected==none_of(ref.d.begin(),ref.d.end(),[](int d){return d>=INF_D;}));
                    assert(b.sum==accumulate(ref.d.begin(),ref.d.end(),0LL));
                    if(b.changed){
                        assert(equal(ref.d.begin(),ref.d.end(),b.dist));
                        for(int t2=0;t2<g.n;t2++)if(t2!=s&&b.dist[t2]!=INF_D){
                            int id=b.parent[t2];
                            assert(id>=0&&x[id]!=day);
                            auto a=g.e[id];const int z=a.a^a.b^t2;
                            assert(b.dist[t2]==b.dist[z]+a.w);
                        }
                    }else assert(equal(ref.d.begin(),ref.d.end(),t.dist));
                    ++stat.full;stat.observed_unreachable+=!b.connected;
                }
                stat.digest=(stat.digest^static_cast<unsigned long long>(b.sum))*1099511628211ULL;
                x[e]=before;x[open]=day;
            }
        }
    }
}
static void print(const Count& s){
    shift17::print();
    cerr<<"queries="<<s.checked<<" independent="<<s.full<<" stock_pops="<<s.pop_ref
        <<" test_pops="<<s.pop_shift<<" no_parent="<<s.not_parent<<" independent_cut="<<s.observed_unreachable
        <<" maxdiff="<<s.maxdiff<<" bad_dist="<<s.mismatched_dist<<" bad_parent="<<s.mismatched_parent
        <<" parent_nodes="<<s.mismatched_vertices<<" other="<<s.mismatched_other<<" digest="<<s.digest<<'\n';
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    mt19937_64 rng(13034135091485444152ULL);
    Count c;
    if(argc==1){
        for(int i=0;i<630;i++){
            Roads r;r.n=4+rng()%38;r.d=3;
            r.adj.resize(r.n);vector<int> x;
            auto e=[&](int a,int b,int day){
                const int id=r.e.size(),w=1+rng()%(i%3?9:3);
                r.e.push_back({a,b,w});x.push_back(day);
                r.adj[a].emplace_back(b,id);r.adj[b].emplace_back(a,id);
            };
            for(int j=0;j<r.n;j++)e(j,(j+1)%r.n,0);
            for(int j=0;j<2*r.n;j++){
                int a=rng()%r.n,b=rng()%r.n;if(a!=b&&rng()%5!=0)e(a,b,rng()%3);
            }
            r.m=r.e.size();r.k=r.m;
            // Examine one established cycle and, separately, residual days
            // with fewer usable arcs, including cases that become disconnected.
            trials(r,x,3,3,12,true,rng,c);
        }
    }else{
        Roads r;if(!r.read())return 2;
        vector<pair<int,int>> xy(r.n);
        for(auto& p:xy)cin>>p.first>>p.second;
        vector<int> x(r.m);
        ifstream f(argv[1]);for(int& v:x){assert(f>>v);--v;}
        const auto initial=x;
        trials(r,x,8,min(6,r.d),90,false,rng,c);
        assert(x==initial);
        if(argc>=3){
            // Replay the actual old proposal stream. The wrapper evaluates
            // reference and replacement before each accepted update.
            Graph g(r);
            SearchStats st;
            sparse17::Profile p;cut_screen17::Profile q;eligibility17::More o;
            auto s=sparse17::balanced(xy);
            shift17::arm=atoi(argv[2]);
            auto out=floor17::search(r,g,s,x,SearchClock::now()+chrono::seconds(15),st,p,q,o,xy);
            assert(st.proposals==AHC017_FIXED_PROPOSALS);
            cerr<<"floor_proposals="<<st.proposals<<" floor_accepted="<<st.accepted<<" floor_updates="<<st.update.calls
                <<" floor_pops="<<st.update.pops<<" floor_cost_initial="<<st.sampled_before<<" floor_cost="<<st.sampled_after<<' ';
            for(int i=0;i<r.m;i++)cout<<out[i]+1<<(i+1==r.m?'\n':' ');
        }
    }
    print(c);
    assert(c.mismatched_dist==0&&c.mismatched_other==0);
    assert(c.mismatched_parent==0);
    assert(!shift17::stat.connect_mismatch&&!shift17::stat.sum_mismatch&&!shift17::stat.dist_mismatch&&!shift17::stat.parent_mismatch);
}
