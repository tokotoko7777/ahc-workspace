// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-query-flow
// MIT. Ordinal-only, apply all directly refuted internal edges of *one*
// spanning tree, even if the queried vertices induce a disconnected subgraph.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <span>
#include <utility>
#include <vector>
namespace ahc_query_splice {
using Edge=std::pair<int,int>;
struct Move{int slot,oracle_slot;};
inline Edge normalized(Edge e){if(e.first>e.second)std::swap(e.first,e.second);return e;}
template<class Merit>
std::vector<Move> plan(int n,std::span<const Edge> tree,std::span<const int> query,
           std::span<const Edge> oracle,Merit merit) {
    const int k=query.size();
    assert(n>=k&&2<=k&&k<=15&&int(oracle.size())==k-1);
    std::vector<int> of(n,-1),p(n,-1);
    for(int i=0;i<k;++i){int x=query[i];assert(0<=x&&x<n&&of[x]<0);of[x]=i;}
    auto root=[&](int x){while(p[x]>=0){if(p[p[x]]>=0)p[x]=p[p[x]];x=p[x];}return x;};
    auto link=[&](int x,int y){x=root(x);y=root(y);if(x==y)return false;if(p[x]>p[y])std::swap(x,y);p[x]+=p[y];p[y]=x;return true;};
    std::array<std::array<std::pair<int,int>,15>,15> adj;
    std::array<std::uint16_t,15> degree{},reply_bits{};
    std::array<Edge,14> ret{};
    std::array<float,14> key{};
    for(int i=0;i<k-1;++i){
        const auto [u,v]=oracle[i];assert(0<=u&&u<n&&0<=v&&v<n&&u!=v);
        int a=of[u],b=of[v];assert(0<=a&&0<=b);
        ret[i]={a,b};adj[a][degree[a]++]={b,i};adj[b][degree[b]++]={a,i};
        reply_bits[a]|=std::uint16_t(1U<<b);reply_bits[b]|=std::uint16_t(1U<<a);
        key[i]=merit(u,v);
    }
    std::array<int,14> slots;
    std::array<Edge,14> cut{},cur{};
    int c=0;
    for(int i=0;i<int(tree.size());++i){
        auto [u,v]=tree[i];assert(0<=u&&u<n&&0<=v&&v<n&&u!=v);
        int a=of[u],b=of[v];
        if(a>=0&&b>=0&&!(reply_bits[a]>>b&1U)){
            assert(c<k-1);slots[c]=i;cut[c]=cur[c]={a,b};++c;
        }else {const bool ok=link(u,v);assert(ok);}
    }
    if(!c)return {};
    std::array<int,15> base;
    for(int i=0;i<k;++i)base[i]=root(query[i]);
    std::vector<Move> out;
    out.reserve(c);
    for(int j=0;j<c;++j){
        // Check the current global cut after contracting *all* unchanged paths,
        // including paths through vertices never observed by this question.
        int d[15];std::iota(d,d+k,0);
        auto r=[&](int x){while(d[x]!=x)x=d[x]=d[d[x]];return x;};
        for(int a=0;a<k;++a)for(int b=0;b<a;++b)if(base[a]==base[b])d[r(a)]=r(b);
        for(int i=0;i<c;++i)if(i!=j)d[r(cur[i].first)]=r(cur[i].second);
        const auto [u,v]=cut[j];assert(r(u)!=r(v));
        int mask=0;
        auto find=[&](auto&& self,int x,int parent,int carry)->bool{
            if(x==v){mask=carry;return true;}
            for(int k0=0;k0<degree[x];++k0){
                auto [y,i]=adj[x][k0];
                if(y!=parent&&self(self,y,x,carry|(1<<i)))return true;
            }
            return false;
        };
        const bool found=find(find,u,-1,0);assert(found);
        int best=-1;
        for(unsigned live=unsigned(mask);live;live&=live-1){
            int i=std::countr_zero(live);
            const auto [a,b]=ret[i];
            if(r(a)!=r(b)&&(best<0||std::pair{key[i],i}<std::pair{key[best],best}))best=i;
        }
        assert(best>=0);
        out.push_back({slots[j],best});cur[j]=ret[best];
    }
    return out;
}
} // namespace ahc_query_splice
// AHC045 query allocation: provenance-preserving small group compression,
// and spending saved (or diverted) queries on multi-edge certifications.
namespace qflow045 {
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
using Clock=certified_mst::Clock;
struct Flow{
    int early=0,boundary=0,small=0,adapt=0,late=0,tree=0;
    int target0=0,free_before=0,reserve=0,mandatory=0;
    int passive=0,far_queries=0,packed_far=0,near_q=0,near_solved=0,near_changes=0,direct=0;
    int cat=0,scored=0,windows=0,refuted=0,changed=0,shadow=0,core_q=0,core_changes=0;
    int64_t prepared=0,priced=0,tree_us=0;
};
struct DSU{
    int p[15];
    DSU(){std::iota(p,p+15,0);}
    int r(int v){while(v!=p[v])v=p[v]=p[p[v]];return v;}
    bool link(int a,int b){a=r(a);b=r(b);if(a==b)return false;p[a]=b;return true;}
};
static Edges restrict_tree(const Edges& T,const std::vector<int>& S){
    Edges E;E.reserve(S.size()-1);
    for(auto [a,b]:T)if(std::binary_search(S.begin(),S.end(),a)&&std::binary_search(S.begin(),S.end(),b))E.emplace_back(a,b);
    if(E.size()+1!=S.size())E.clear();
    return E;
}
static bool strict_separation(const Model& m,const std::vector<int>& A,const std::vector<int>& B,float threshold){
    if(A.size()+B.size()>size_t(m.limit))return false;
    for(int x:A)for(int y:B)if(m.lower[m.edge(x,y)]<=threshold)return false;
    return true;
}
static float upper_bottleneck(const Model& m,const std::vector<int>& S){
    float d[15],out=0;
    const int n=S.size();assert(n<=m.limit&&n>=1);
    std::fill_n(d,n,1e9f);d[0]=0;
    unsigned used=0;
    for(int j=0;j<n;++j){
        int at=-1;
        for(int i=0;i<n;++i)if(!(used>>i&1)&&(at<0||d[i]<d[at]))at=i;
        used|=1u<<at;out=std::max(out,d[at]);
        for(int i=0;i<n;++i)if(!(used>>i&1))d[i]=std::min(d[i],m.upper[m.edge(S[at],S[i])]);
    }
    return out;
}
struct Split{bool valid=false;uint32_t mask=0;int edge=-1;float merit=0;};
static Split pair_split(const Model& m,const Edges& ret,const std::vector<int>& U,int na,
                        unsigned base){
    const int n=U.size(),nb=n-na;
    assert(n<=m.limit&&n>=4&&na>=2&&nb>=2);
    std::array<std::pair<int,int>,15> edges{};
    int local_id[15],at[15],i0=0,i1=na;
    for(int i=0;i<n;++i){
        int t=(base>>i&1U)?i0++:i1++;
        local_id[i]=t;at[t]=i;
    }
    assert(i0==na&&i1==n);
    for(int i=0;i<int(ret.size());++i){
        auto [u,v]=ret[i];
        int x=int(std::lower_bound(U.begin(),U.end(),u)-U.begin());
        int y=int(std::lower_bound(U.begin(),U.end(),v)-U.begin());
        assert(x<n&&y<n&&x!=y&&U[x]==u&&U[y]==v);
        edges[i]={local_id[x],local_id[y]};
    }
    auto cuts=ahc045_treecut_flat::options(n,na,std::span<const std::pair<int,int>>(edges.data(),n-1));
    Split best;int hm=std::numeric_limits<int>::max();
    for(auto c:cuts){
        auto [a,b]=edges[c.edge];
        assert((a<na)!=(b<na));
        unsigned mask=0;
        for(int i=0;i<n;++i)if(c.a>>i&1U)mask|=1U<<at[i];
        assert(mask!=base);
        const float w=m.length(U[at[a]],U[at[b]]);
        int h=std::popcount(base^mask);
        if(!best.valid||std::tuple{w,-h,-c.edge}>std::tuple{best.merit,-hm,-best.edge}){best={true,mask,c.edge,w};hm=h;}
    }
    return best;
}
static void small(Model& m,G& G0,std::vector<Edges>& known,Flow& f){
    int n=m.n,mm=m.m,L=m.limit,missing=f.mandatory;
    G sets=G0;
    for(auto& s:sets)std::sort(s.begin(),s.end());
    const auto t0=Clock::now();
    const auto until=std::min(m.stop-std::chrono::milliseconds(360),t0+std::chrono::milliseconds(36));
    auto eligible=[&](int g){return sets[g].size()>=3&&int(sets[g].size())<=L&&known[g].empty();};
    auto store=[&](int i,Edges e){
        assert(eligible(i) && e.size()+1==sets[i].size() && missing>0);
        known[i]=std::move(e);--missing;
    };
    if constexpr(QF_PACK!=0){
        std::vector<int> who(n);
        for(int g=0;g<mm;++g)for(int x:sets[g])who[x]=g;
        std::vector<int> cnt(mm),gs;
        for(const auto& r:m.qf_tape){
            gs.clear();
            for(int v:r.cities){int g=who[v];if(!cnt[g]++)gs.push_back(g);}
            for(int g:gs){
                if(eligible(g)&&cnt[g]==int(sets[g].size())){
                    auto T=restrict_tree(r.tree,sets[g]);
                    if(!T.empty()){++f.passive;store(g,std::move(T));}
                }
                cnt[g]=0;
            }
        }
        auto group_near=[&](int a,int b){
            float z=1e9;
            for(int u:sets[a])for(int v:sets[b])z=std::min(z,m.length(u,v));
            return z;
        };
        if constexpr(QF_PACK>=2){
            // Near pair: cut the *true* union tree at a cardinality preserving
            // edge crossing the old partition. This is a proved improvement,
            // not just a guess about which groups should join.
            const auto narrow=std::min(until,Clock::now()+std::chrono::milliseconds(17));
            using Pair=std::tuple<float,int,int>;
            std::vector<Pair> pair;
            std::vector<std::array<float,2>> stat(mm,{1e9f,0.f});
            for(int g=0;g<mm;++g)if(eligible(g)&&sets[g].size()+3<=size_t(L)){
                auto [val,T]=m.mst(sets[g],true);float z=0;
                for(auto [u,v]:T)z=std::max(z,m.length(u,v));
                stat[g]={float(val),z};
            }
            for(int i=0;i<mm&&Clock::now()<narrow;++i)if(stat[i][0]<1e8f)
                for(int j=0;j<i;++j)if(stat[j][0]<1e8f&&sets[i].size()+sets[j].size()<=size_t(L)){
                    const float d=group_near(i,j);
                    if(d>1.25f*m.width)continue;
                    // Only spend a query on potential repartitions with a plausible
                    // long cut; a distant certifiable pair belongs in the far arm.
                    float rank=std::max(stat[i][1],stat[j][1])-d+.2f*std::min(stat[i][1],stat[j][1]);
                    if(rank>0)pair.emplace_back(-rank,i,j);
                }
            std::sort(pair.begin(),pair.end());
            std::vector<unsigned char> done(mm);
            const int cap=QF_PACK==3?mm:std::max(8,missing/4);
            int failed=0;
            for(auto [rank,a,b]:pair){
                if(f.near_q>=cap||failed>std::max(3,f.near_q/5)||Clock::now()>=narrow||m.used+missing>=m.budget)break;
                if(done[a]||done[b]||!eligible(a)||!eligible(b))continue;
                done[a]=done[b]=1;
                std::vector<int> U;
                std::set_union(sets[a].begin(),sets[a].end(),sets[b].begin(),sets[b].end(),std::back_inserter(U));
                unsigned old=0;
                for(int i=0;i<int(U.size());++i)if(std::binary_search(sets[a].begin(),sets[a].end(),U[i]))old|=1u<<i;
                const int before=missing;
                const auto res=m.query(U,false);
                ++f.near_q;
                const auto cut=pair_split(m,res,U,sets[a].size(),old);
                if(cut.valid){
                    std::vector<int> A,B;Edges x,y;
                    for(int i=0;i<int(U.size());++i)((cut.mask>>i&1)?A:B).push_back(U[i]);
                    for(int i=0;i<int(res.size());++i)if(i!=cut.edge){
                        auto [u,v]=res[i];bool k=std::binary_search(A.begin(),A.end(),u);
                        assert(k==std::binary_search(A.begin(),A.end(),v));
                        (k?x:y).push_back({u,v});
                    }
#ifdef QFLOW_AUDIT
                    auto [x0,y0]=res[cut.edge];
                    std::cerr<<"QFPAIR "<<m.used<<' '<<a<<' '<<b<<' '<<old<<' '<<cut.mask<<' '<<x0<<' '<<y0<<'\n';
#endif
                    store(a,std::move(x));store(b,std::move(y));
                    if(A!=sets[a])++f.near_changes;
                    sets[a]=A;sets[b]=B;G0[a]=std::move(A);G0[b]=std::move(B);
                }else{
                    for(int g:{a,b}){
                        auto E=restrict_tree(res,sets[g]);
                        if(!E.empty())store(g,std::move(E));
                    }
                }
                f.near_solved+=before-missing;failed+=before==missing;
            }
        }
        // Robust compression: every one of the groups is internally connected
        // by its bottleneck upper bound *before* any cross edge is eligible.
        if(L>=6){
            std::vector<int> left;
            std::vector<float> bottleneck(mm);
            for(int i=0;i<mm;++i)if(eligible(i)&&sets[i].size()+3<=size_t(L)){
                left.push_back(i);bottleneck[i]=upper_bottleneck(m,sets[i]);
            }
            std::stable_sort(left.begin(),left.end(),[&](int a,int b){
                return std::pair{-int(sets[a].size()),a}<std::pair{-int(sets[b].size()),b};
            });
            for(int root:left){
                if(Clock::now()>=until)break;
                if(!eligible(root))continue;
                std::vector<int> pick{root};
                int total=sets[root].size();
                for(int j:left)if(total+3<=L&&j!=root&&eligible(j)&&total+int(sets[j].size())<=L){
                    if(std::find(pick.begin(),pick.end(),j)!=pick.end())continue;
                    if(std::all_of(pick.begin(),pick.end(),[&](int i){
                        return strict_separation(m,sets[i],sets[j],std::max(bottleneck[i],bottleneck[j]));
                    })){
                        pick.push_back(j);total+=sets[j].size();
                    }
                }
                if(pick.size()<2)continue;
                std::vector<int> U;
                for(int g:pick)U.insert(U.end(),sets[g].begin(),sets[g].end());
                std::sort(U.begin(),U.end());assert(m.used+missing<=m.budget);
                const auto T=m.query(U,false);
#ifdef QFLOW_AUDIT
                std::cerr<<"QFPACK "<<m.used;
                for(int i:pick)std::cerr<<' '<<sets[i].size();
                std::cerr<<'\n';
#endif
                for(int i:pick){
                    auto e=restrict_tree(T,sets[i]);assert(!e.empty());
                    store(i,std::move(e));
                }
                ++f.far_queries;f.packed_far+=pick.size();
            }
        }
    }
    // The mandatory work cannot be traded for exploratory probes.
    for(int g=0;g<mm;++g)if(eligible(g)){
        assert(m.used<m.budget);
        store(g,m.query(G0[g],false));++f.direct;
    }
    assert(!missing);
    f.small=m.used;
    f.prepared=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t0).count();
}

struct Win{
    int h=-1;
    std::vector<int> s,slot;
    multi_cut045::Local local;
    float fast=0,val=0,cut=0;
};
static P simple_panel(const Model& m){
    P out(4,std::vector<std::array<int,2>>(m.n));
    uint64_t state=0xef555146f4a5cdd3ULL;
    auto step=[&](){state^=state<<13;state^=state>>7;state^=state<<17;return state;};
    for(int i=0;i<m.n;++i){
        const auto box=m.pos[i];
        int L[2]{box.lx,box.ly},R[2]{box.rx,box.ry};
        for(int xy=0;xy<2;++xy){
            int a[4]{1,3,5,7};
            for(int j=3;j>0;--j)std::swap(a[j],a[step()%(j+1)]);
            for(int j=0;j<4;++j)out[j][i][xy]=L[xy]+(R[xy]-L[xy])*a[j]/8;
        }
    }
    return out;
}
static void eval(Win& w,const Model& m,const Edges& e,const P& panel){
    std::array<std::pair<int,int>,15> local{};
    const int n=w.s.size();int E=w.slot.size();
    for(int i=0;i<E;++i){
        auto [x,y]=e[w.slot[i]];
        int a=std::lower_bound(w.s.begin(),w.s.end(),x)-w.s.begin();
        int b=std::lower_bound(w.s.begin(),w.s.end(),y)-w.s.begin();
        if(a>b)std::swap(a,b);
        assert(0<=a&&a<b&&b<n&&w.s[a]==std::min(x,y)&&w.s[b]==std::max(x,y));
        local[i]={a,b};
    }
    float aggregate=0,positive=0,cuts=0;
    for(auto& s:panel){
        multi_cut045::Matrix d{};
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            const auto a=s[w.s[i]],b=s[w.s[j]];
            int dx=a[0]-b[0],dy=a[1]-b[1];
            d[i*15+j]=int(std::sqrt(double(dx*dx+dy*dy)));
        }
        auto ans=multi_cut045::predict(d,n);
        int sum=0,k=0;
        for(int j=0;j<E;++j){
            auto [a,b]=local[j];
            sum+=d[a*15+b];k+=!ans.kept[a*15+b];
        }
        for(int j=0;j<n-1;++j)sum-=ans.tree[j].w;
        if(E+1==n){
            assert(sum>=0);
            aggregate+=sum;positive+=sum>0;cuts+=k;
        }else{
            const auto v=multi_cut045::value<true>(w.local,d,ans,(1U<<E)-1);
            assert(v.joint>=0&&v.refuted==k);
            aggregate+=v.joint;positive+=v.joint>0;cuts+=v.refuted;
        }
    }
    w.val=aggregate/panel.size();w.cut=cuts/panel.size();
    if constexpr(QF_TAIL==2)w.val+=0.007f*m.width*std::max(0.0f,w.cut-1);
}
static void treelets(Model& m,const G& g,std::vector<Edges>& known,Flow& f,const P& cached){
    const int n=m.n,L=m.limit;
    const auto start=Clock::now();
    const auto until=std::min(m.stop-std::chrono::milliseconds(8),start+std::chrono::milliseconds(55));
    if(m.used>=m.budget||start+std::chrono::milliseconds(3)>=until)return;
    std::set<std::vector<int>> seen;
    for(const auto& r:m.qf_tape){
        auto s=r.cities;std::sort(s.begin(),s.end());seen.insert(std::move(s));
    }
    std::vector<std::vector<std::pair<int,int>>> adj(n);
    std::vector<int> parent(n,-1),depth(n),t0(n),t1(n),mark(n,-1);
    int tick=0;
    for(int h=0;h<m.m;++h)if(int(g[h].size())>L){
        assert(known[h].size()+1==g[h].size());
        for(int j=0;j<int(known[h].size());++j){
            auto [a,b]=known[h][j];adj[a].emplace_back(b,j);adj[b].emplace_back(a,j);
        }
        auto go=[&](auto&& recurse,int u,int p,int k)->void{
            parent[u]=p;t0[u]=tick++;
            for(auto [v,j]:adj[u])if(v!=p){depth[v]=depth[u]+1;recurse(recurse,v,u,j);}
            t1[u]=tick;
        };
        go(go,g[h][0],-1,-1);
    }
    const auto prep=std::min(until,start+std::chrono::milliseconds(22));
    std::vector<Win> W;
    int tag=0;
    auto grow=[&](int h,int a,std::vector<int> s,float v){
        ++tag;
        for(int u:s)mark[u]=tag;
        std::vector<int> border;
        for(int u:s)for(auto [p,j]:adj[u])if(mark[p]!=tag)border.push_back(p);
        float extra=0;
        while(int(s.size())<L&&!border.empty()){
            auto merit=[&](int x){return std::pair{m.length(a,x),x};};
            auto it=std::min_element(border.begin(),border.end(),[&](int x,int y){return merit(x)<merit(y);});
            int u=*it;*it=border.back();border.pop_back();
            if(mark[u]==tag)continue;
            float chord=1e9f,longest=0;
            for(int p:s)chord=std::min(chord,m.lower[m.edge(p,u)]);
            for(auto [p,j]:adj[u])if(mark[p]==tag)longest=std::max(longest,m.length(p,u));
            extra+=std::max(0.f,longest-chord);
            mark[u]=tag;s.push_back(u);
            for(auto [p,j]:adj[u])if(mark[p]!=tag)border.push_back(p);
        }
        if(s.size()!=size_t(L))return;
        std::sort(s.begin(),s.end());
        if(!seen.insert(s).second)return;
        Win q;q.h=h;q.s=std::move(s);q.slot.reserve(L-1);
        for(int u:q.s)for(auto [v,j]:adj[u])if(mark[v]==tag&&u<v)q.slot.push_back(j);
        if(q.slot.empty())return;
        assert(q.slot.size()<size_t(L));
        q.local.l=L;q.local.k=q.slot.size();
        for(int j=0;j<q.local.k;++j){
            auto [a,b]=known[h][q.slot[j]];
            if(a>b)std::swap(a,b);
            q.local.cut[j]={int(std::lower_bound(q.s.begin(),q.s.end(),a)-q.s.begin()),
                            int(std::lower_bound(q.s.begin(),q.s.end(),b)-q.s.begin())};
            int mid=parent[a]==b?a:b;assert(parent[mid]==(mid==a?b:a));
            for(int k=0;k<L;++k)if(t0[mid]<=t0[q.s[k]]&&t0[q.s[k]]<t1[mid])q.local.side[k]|=1U<<j;
        }
        q.fast=v+0.25f*extra;
        W.push_back(std::move(q));
    };
    for(int h=0;h<m.m&&Clock::now()<prep;++h)if(int(g[h].size())>L){
        auto& s=g[h];
        for(int a:s){
            if(Clock::now()>=prep)break;
            grow(h,a,{a},0.0f);
            const int k=std::min(9,int(s.size()));
            int near[12];
            iq045::nearest<12>(s.size(),-1,k,[&](int i){return m.length(a,s[i]);},near);
            std::vector<int> best,best_x;
            float best_v=0,best_shortcut=0;
            for(int i=0;i<k;++i){
                int b=s[near[i]];if(b==a||parent[a]==b||parent[b]==a)continue;
                int x=a,y=b;float worst=0;
                std::vector<int> path;
                while(x!=y&&int(path.size())<L){
                    if(depth[x]<depth[y])std::swap(x,y);
                    path.push_back(x);
                    assert(parent[x]>=0);
                    worst=std::max(worst,m.upper[m.edge(x,parent[x])]);x=parent[x];
                }
                if(x==y&&int(path.size())<L){
                    path.push_back(x);
                    const float score=(worst-m.lower[m.edge(a,b)])/(1.f+0.14f*path.size());
                    if(score>best_v)best_v=score,best=std::move(path);
                }
                if constexpr(QF_V2!=0){
                    int u=a,v=b,p=-1,q=-1;float risk=0;
                    const float lo=m.lower[m.edge(a,b)];
                    const float mx=m.length(a,b);
                    int hops=0;
                    while(u!=v&&hops++<72){
                        if(depth[u]<depth[v])std::swap(u,v);
                        const int z=parent[u],e=m.edge(u,z);
                        float upper=m.upper[e];
                        float a0=std::max(0.f,m.cost[e]-mx)+.5f*std::max(0.f,upper-lo);
                        if(L>=4||u==a||u==b||z==a||z==b){
                            if(a0>risk)p=u,q=z,risk=a0;
                        }
                        u=z;
                    }
                    if(risk>best_shortcut){
                        std::vector<int> sample{a,b,p,q};
                        std::sort(sample.begin(),sample.end());
                        sample.erase(std::unique(sample.begin(),sample.end()),sample.end());
                        if(int(sample.size())<=L)best_shortcut=risk,best_x=std::move(sample);
                    }
                }
            }
            if(!best.empty())grow(h,a,std::move(best),best_v);
            if(!best_x.empty())grow(h,a,std::move(best_x),best_shortcut);
        }
    }
    f.cat=W.size();
    if(W.empty())return;
    std::sort(W.begin(),W.end(),[](auto& a,auto& b){
        if(a.fast!=b.fast)return a.fast>b.fast;
        return a.s<b.s;
    });
    const auto fit0=Clock::now();
    P hold;const P& panel=cached.size()>=2?cached:(hold=simple_panel(m));
    const auto fit_end=std::min(until-std::chrono::milliseconds(5),fit0+std::chrono::milliseconds(24));
    int cap=std::min(int(W.size()),std::max(128,(m.budget-m.used)*20));
    for(int i=0;i<cap&&Clock::now()<fit_end;++i){
        eval(W[i],m,known[W[i].h],panel);++f.scored;
    }
    W.resize(f.scored);
    std::sort(W.begin(),W.end(),[](auto& a,auto& b){
        if(a.val!=b.val)return a.val>b.val;
        if(a.cut!=b.cut)return a.cut>b.cut;
        return a.s<b.s;
    });
    std::vector<unsigned char> used(n);
    for(auto& w:W){
        if(m.used>=m.budget||Clock::now()>=until||w.val<2)break;
        if(std::any_of(w.s.begin(),w.s.end(),[&](int v){return used[v]!=0;}))continue;
        for(int v:w.s)used[v]=1;
        auto ret=m.query(w.s,false);
        auto& T=known[w.h];
        int gone=0;
        for(int j:w.slot){
            const auto [a,b]=T[j];
            gone+=std::none_of(ret.begin(),ret.end(),[&](auto e){return e==std::pair{a,b}||e==std::pair{b,a};});
        }
        ++f.windows;f.refuted+=gone;f.changed+=gone>0;
        if(w.slot.size()+1==w.s.size()){
#ifdef QFLOW_AUDIT
            std::cerr<<"QFTREE "<<w.h<<' '<<m.used<<' '<<gone;
            for(int j:w.slot)std::cerr<<' '<<T[j].first<<' '<<T[j].second;
            std::cerr<<'\n';
#endif
            for(int i=0;i<int(w.slot.size());++i)T[w.slot[i]]=ret[i];
        }else{
            auto steps=ahc_query_splice::plan(m.n,T,w.s,ret,[&](int x,int y){return m.length(x,y);});
            assert(int(steps.size())==gone);
#ifdef QFLOW_AUDIT
            std::cerr<<"QFDEL "<<w.h<<' '<<m.used<<' '<<steps.size();
#endif
            for(auto u:steps){
#ifdef QFLOW_AUDIT
                auto [x,y]=T[u.slot];auto [a,b]=ret[u.oracle_slot];
                std::cerr<<' '<<x<<' '<<y<<' '<<a<<' '<<b;
#endif
                T[u.slot]=ret[u.oracle_slot];
            }
#ifdef QFLOW_AUDIT
            std::cerr<<'\n';
#endif
        }
    }
    f.priced=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-fit0).count();
    f.tree_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
}
}
