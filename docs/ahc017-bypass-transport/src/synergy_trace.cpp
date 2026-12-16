#define AHC017_NO_MAIN
#define AHC017_BYPASS_ARM 1
#include "engine-repriced.cpp"
#include <fstream>
#include <iomanip>
struct Candidate{int day,a,b,band;I64 nest;};
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Roads r;if(!r.read())return 3;
    Graph g(r);std::vector<std::pair<int,int>> xy(r.n);
    for(auto& q:xy)std::cin>>q.first>>q.second;
    auto sites=sparse17::balanced(xy);
    std::ifstream f(argv[1]);std::vector<int> old(r.m),load(r.d);
    for(int& x:old){f>>x;--x;assert(x>=0&&x<r.d);++load[x];}
    assert(*std::max_element(load.begin(),load.end())<=r.k);
    auto chosen=batch17::rank_open(r,g,sites,old,SearchClock::now()+std::chrono::seconds(8),0);
    assert(!chosen.empty());
    int nr=4;
    std::vector<int> day=old; for(int e:chosen)day[e]=-1;
    Distances work(g,day);
    std::vector<Tree> tb(r.d*nr);std::vector<I64> single(r.m*r.d,-1);
    for(int d=0;d<r.d;++d)for(int k=0;k<nr;++k)assert(work.initialize(tb[d*nr+k],sites.source[k],d));
    std::vector<int> stack;
    for(int e:chosen){
       const auto [u,v,w]=r.e[e];int d,vv;
       std::vector<int> dd,par;
       r.shortest(u,v,e,dd,par,stack);
       bypass17::record(r,e,1,dd,par);
    }
    auto in_route=[&](int a,int b){
        auto& x=bypass17::evidence[a].route[0].edges;
        return std::binary_search(x.begin(),x.end(),b);
    };
    std::vector<Candidate> cand[6];
    for(int d=0;d<r.d;++d)for(size_t i=0;i<chosen.size();++i)for(size_t j=i+1;j<chosen.size();++j){
        int a=chosen[i],b=chosen[j];I64 nest=0;int shared=0;
        const auto aa=r.e[a],bb=r.e[b];
        for(int k=0;k<nr;++k){
            auto& t=tb[d*nr+k];
            int x=t.parent[aa.a]==a?aa.a:(t.parent[aa.b]==a?aa.b:-1);
            int y=t.parent[bb.a]==b?bb.a:(t.parent[bb.b]==b?bb.b:-1);
            if(x<0||y<0)continue;
            ++shared;
            if(t.tin[x]<=t.tin[y]&&t.tin[y]<t.tout[x])nest+=(t.tout[y]-t.tin[y])*sites.weight[k];
            if(t.tin[y]<=t.tin[x]&&t.tin[x]<t.tout[y])nest+=(t.tout[x]-t.tin[x])*sites.weight[k];
        }
        bool bypass=in_route(a,b)||in_route(b,a);
        int band=bypass?(nest>0?0:1):(nest>0?2:shared>0?3:4);
        if(nest>0&&old[a]!=old[b])cand[5].push_back({d,a,b,5,nest});
        cand[band].push_back({d,a,b,band,nest});
    }
    std::mt19937 random(0x17317);
    for(auto& arr:cand)std::shuffle(arr.begin(),arr.end(),random);
    auto wcost=[&](int d,int a,int b,bool direct){
        int edges[2]={a,b};day[a]=d;if(b>=0)day[b]=d;
        I64 cost=0;
        for(int k=0;k<nr;++k){
            auto& t=tb[d*nr+k];
            if(direct){bool ok;I64 value=work.full_sum(t.source,d,&ok);if(!ok){cost=-1;break;}
                cost+=(value-t.sum)*sites.weight[k];continue;}
            Patch p;UpdateStats u;
            bundle17::update(work,t,d,nullptr,0,edges,b<0?1:2,p,u);
            if(!p.connected){cost=-1;break;}
            cost+=(p.sum-t.sum)*sites.weight[k];
        }
        day[a]=-1;if(b>=0)day[b]=-1;return cost;
    };
    auto once=[&](int d,int a){auto& val=single[d*r.m+a];if(val==-1)val=wcost(d,a,-1,false);return val;};
    std::cout<<"band,avail,day,edge1,edge2,root_nesting,solo1,solo2,joint\n";
    for(int k=0;k<6;++k)for(size_t j=0;j<std::min<size_t>(48,cand[k].size());++j){
        auto p=cand[k][j];
        auto a=once(p.day,p.a),b=once(p.day,p.b),c=wcost(p.day,p.a,p.b,false);
        if(j<12){assert(a==wcost(p.day,p.a,-1,true));assert(b==wcost(p.day,p.b,-1,true));assert(c==wcost(p.day,p.a,p.b,true));}
#ifdef AHC017_TRACE_ENVELOPE
        int tested=0,equal=0,checked=0;
        for(int k=0;k<nr;++k){
            auto& t=tb[p.day*nr+k];
            int d1[MAXV],d2[MAXV],joint[MAXV],par[MAXV],h[MAXV];bool affected[MAXV]={};
            day[p.a]=p.day;
            work.compute(t.source,p.day,d1,par);
            day[p.a]=-1;day[p.b]=p.day;
            work.compute(t.source,p.day,d2,par);
            day[p.a]=p.day;
            work.compute(t.source,p.day,joint,par);
            day[p.a]=day[p.b]=-1;
            bool stable=true,finite=true;
            for(int u=0;u<g.n;++u){
                h[u]=std::max(d1[u],d2[u]);stable&=h[u]==joint[u];finite&=h[u]<INF_D;
                assert(h[u]<=joint[u]);affected[u]=h[u]!=t.dist[u];
            }
            if(!finite)continue;
            bool cert=true;
            for(int u=0;u<g.n;++u)if(u!=t.source){
                int e=t.parent[u],v=g.e[e].a^g.e[e].b^u;
                if(!affected[u]&&!affected[v]&&e!=p.a&&e!=p.b)continue;
                ++checked;bool tight=false;
                for(auto [v,e]:r.adj[u])if(e!=p.a&&e!=p.b&&day[e]!=p.day&&h[v]+r.e[e].w==h[u]){
                    tight=true;break;
                }
                cert&=tight;
            }
            assert(cert==stable);
            ++tested;equal+=cert;
        }
        std::cerr<<k<<','<<tested<<','<<equal<<','<<checked<<','<<g.n*tested<<'\n';
#endif
        std::cout<<k<<','<<cand[k].size()<<','<<p.day<<','<<p.a<<','<<p.b<<','<<p.nest<<','<<a<<','<<b<<','<<c<<'\n';
    }
}
