#ifndef AHC017_BYPASS_ARM
#define AHC017_BYPASS_ARM 0
#endif
#ifndef AHC017_BYPASS_INIT_ONLY
#define AHC017_BYPASS_INIT_ONLY 0
#endif
#ifndef AHC017_BYPASS_CAP
#define AHC017_BYPASS_CAP 1200
#endif
#ifndef AHC017_BYPASS_POOL
#define AHC017_BYPASS_POOL 3
#endif
#ifndef AHC017_BYPASS_TRIES
#define AHC017_BYPASS_TRIES 3
#endif
#ifndef AHC017_BYPASS_ORDER
#define AHC017_BYPASS_ORDER 0
#endif
#ifndef AHC017_BYPASS_GUARD
#define AHC017_BYPASS_GUARD 8
#endif
namespace bypass17 {
struct Witness{int len=0;std::vector<int> edges;};
struct Entry{int traffic=0;std::vector<Witness> route;std::vector<int> must;};
inline std::vector<Entry> evidence;
struct Stats{long long parents=0,tie_edges=0,shared=0,members=0,unique_members=0,pathed=0,improved=0,
    distance_calls=0,placed=0,failed=0,checked=0,selected=0,compares=0,own_before=0,own_after=0,
    prepare_us=0,construct_us=0,alt_count=0,empty=0,requested=0,capacity_fallback=0;};
inline Stats diag;
template<class R>
std::vector<int> mandatory(const R& r,int owner,int target,const std::vector<int>& d){
    if(d[target]>=1'000'000'000)return {};
    std::vector<std::pair<int,int>> events;
    std::vector<char> seen(r.n);
    std::vector<int> todo{target};
    seen[target]=1;
    for(size_t pos=0;pos<todo.size();++pos){
        int b=todo[pos];
        for(auto [a,id]:r.adj[b])if(id!=owner&&d[a]+r.e[id].w==d[b]){
            events.emplace_back(d[a],id+1);
            events.emplace_back(d[b],-id-1);
            if(!seen[a]){todo.push_back(a);seen[a]=1;}
        }
    }
    std::sort(events.begin(),events.end());
    std::vector<int> out;
    int active=0,sole=0;
    for(size_t j=0;j<events.size();){
        int t=events[j].first;
        do {
            int id=events[j++].second;
            active+=(id>0?1:-1);sole^=std::abs(id);
        }while(j<events.size()&&events[j].first==t);
        if(active==1)out.push_back(sole-1);
    }
    assert(active==0&&sole==0);
    std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());
    return out;
}
template<class R>
void record(const R& r,int e,int traffic,const std::vector<int>& d,const std::vector<int>& p){
    if(evidence.empty())evidence.resize(r.m);
    int a=r.e[e].a,b=r.e[e].b;
    auto& rec=evidence[e];rec.traffic=traffic;
    if(d[b]>=1'000'000'000)return;
    Witness x;x.len=d[b];
    for(int v=b;v!=a;v=r.other(v,p[v])){assert(p[v]>=0);x.edges.push_back(p[v]);}
    std::sort(x.edges.begin(),x.edges.end());
    rec.must=mandatory(r,e,b,d);
    ++diag.parents;diag.members+=x.edges.size();diag.unique_members+=rec.must.size();
    diag.tie_edges+=x.edges.size()!=rec.must.size();
    rec.route.push_back(std::move(x));
}
}
