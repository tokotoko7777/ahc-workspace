#ifndef AHC_FIXED_CORE_MST_HPP
#define AHC_FIXED_CORE_MST_HPP
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace fixed_core_mst {
// Non-negative finite complete-graph weights; the canonical order is
// (weight, min(label[a],label[b]), max(label[a],label[b])). Core vertices
// are [0,ncore), at least one. Remaining <=18 villages are optional.
// Public Result edges retain input-local endpoints and original rank keys.
template<class Weight=double> struct Kernel {
    static_assert(std::is_arithmetic_v<Weight>);
    struct Edge{int u,v;Weight w;};
    struct Answer{long double value=0;std::vector<Edge> edges;};
    struct Table{
        std::vector<long double> value; // one entry per COMPLETE mask, contiguous from 0
        std::vector<std::uint32_t> place;
        std::vector<std::uint32_t> arena;
        std::int64_t scans=0;
        bool complete=false;
    };
    struct Info{
        int core_cities=0,optional_cities=0,fixed_edges=0,retained_tree_edges=0,
            original_spokes=0,retained_spokes=0,compact_edges=0;
    } info;
    struct DSU{
        std::vector<int> p;
        explicit DSU(int n):p(n,-1){}
        void clear(){std::fill(p.begin(),p.end(),-1);}
        int root(int u){while(p[u]>=0){if(p[p[u]]>=0)p[u]=p[p[u]];u=p[u];}return u;}
        bool join(int a,int b){
            a=root(a);b=root(b);if(a==b)return false;
            if(p[a]>p[b])std::swap(a,b);
            p[a]+=p[b];p[b]=a;return true;
        }
    };
    struct Small{
        Edge e;
        int a,b;
        std::uint32_t must;
    };
    int core=0,optional=0,roots=0;
    std::vector<int> labels;
    std::vector<Edge> fixed;
    std::vector<Small> edge;
    std::vector<std::uint32_t> base;
    std::vector<std::vector<std::uint32_t>> incident;
    long double added=0;

    auto key(const Edge& e)const{
        const int a=labels[e.u],b=labels[e.v];
        return std::tuple{e.w,std::min(a,b),std::max(a,b)};
    }
    bool earlier(const Edge& a,const Edge& b)const{return key(a)<key(b);}

    template<class WFn,class Stop>
    static std::optional<Kernel> make(std::span<const int> label,int C,WFn weight,Stop stop){
        const int n=label.size(),b=n-C;
        if(C<1||b<0||b>18||n>65535)return std::nullopt;
        Kernel k;k.core=C;k.optional=b;k.labels.assign(label.begin(),label.end());
        k.info.core_cities=C;k.info.optional_cities=b;
        std::vector<int> keys(label.begin(),label.end());std::sort(keys.begin(),keys.end());
        if(std::adjacent_find(keys.begin(),keys.end())!=keys.end())return std::nullopt;
        const auto less=[&](const auto& a,const auto& b){return k.earlier(a,b);};
        auto edge=[&](int u,int v){
            if(u>v)std::swap(u,v);
            const auto t=Weight(weight(u,v));
            assert(t>=Weight(0)&&std::isfinite((long double)t));
            return Edge{u,v,t};
        };
        // Prim with unique canonical keys is the same canonical MST as Kruskal.
        std::vector<Edge> tree;
        std::vector<unsigned char> used(C);
        std::vector<std::optional<Edge>> light(C);
        int v=0;
        for(int z=0;z<C;++z){
            if(stop())return std::nullopt;
            assert(0<=v&&v<C&&!used[v]);
            if(light[v])tree.push_back(*light[v]);
            used[v]=1;int best=-1;
            for(int j=0;j<C;++j)if(!used[j]){
                auto x=edge(v,j);
                if(!light[j]||less(x,*light[j]))light[j]=x;
                if(best<0||less(*light[j],*light[best]))best=j;
            }
            v=best;
        }
        assert(int(tree.size())==C-1);
        std::sort(tree.begin(),tree.end(),less);
        std::vector<Edge> spokes;
        std::vector<unsigned char> terminal(C);
        std::vector<Edge> star;star.reserve(C);
        DSU ds(n);
        for(int u=C;u<n;++u){
            if(stop())return std::nullopt;
            star.clear();ds.clear();
            for(int i=0;i<C;++i)star.push_back(edge(i,u));
            std::sort(star.begin(),star.end(),less);
            int a=0,b=0,gates=0;
            while(gates<C){
                const bool choose=a==C-1||(b<C&&less(star[b],tree[a]));
                const auto e=choose?star[b++]:tree[a++];
                if(ds.join(e.u,e.v)){
                    ++gates;
                    if(choose){spokes.push_back(e);terminal[e.u]=1;}
                }
            }
        }
        k.info.original_spokes=C*b;k.info.retained_spokes=spokes.size();
        const int T=tree.size();
        std::vector<std::vector<int>> adj(C);
        for(int i=0;i<T;++i){
            const auto e=tree[i];adj[e.u].push_back(i);adj[e.v].push_back(i);
        }
        std::vector<int> degree(C),queue;
        for(int u=0;u<C;++u){
            degree[u]=adj[u].size();
            if(degree[u]==1&&!terminal[u])queue.push_back(u);
        }
        std::vector<unsigned char> mandatory(T),seen(T);
        for(std::size_t i=0;i<queue.size();++i){
            const int u=queue[i];
            if(degree[u]!=1)continue;
            for(int id:adj[u])if(!mandatory[id]){
                mandatory[id]=1;--degree[u];
                const int v=tree[id].u^tree[id].v^u;
                if(--degree[v]==1&&!terminal[v])queue.push_back(v);
                break;
            }
        }
        std::vector<unsigned char> boundary(C);
        for(int i=0;i<C;++i)boundary[i]=terminal[i]||degree[i]!=2;
        for(int u=0;u<C;++u)if(boundary[u]){
            if(stop())return std::nullopt;
            for(int j:adj[u])if(!mandatory[j]&&!seen[j]){
                int here=u,edge_id=j,hi=j;
                for(;;){
                    assert(!seen[edge_id]&&!mandatory[edge_id]);
                    seen[edge_id]=1;
                    if(less(tree[hi],tree[edge_id])){mandatory[hi]=1;hi=edge_id;}
                    else if(hi!=edge_id)mandatory[edge_id]=1;
                    const int v=tree[edge_id].u^tree[edge_id].v^here;
                    if(boundary[v])break;
                    int next=-1;
                    for(int h:adj[v])if(!mandatory[h]&&!seen[h]){assert(next<0);next=h;}
                    assert(next>=0);edge_id=next;here=v;
                }
            }
        }
        ds.clear();
        std::vector<Edge> compact;
        for(int j=0;j<T;++j){
            auto e=tree[j];
            if(mandatory[j]){
                const bool joined=ds.join(e.u,e.v);assert(joined);
                k.fixed.push_back(e);k.added+=e.w;
            }else{
                assert(seen[j]);
                compact.push_back(e);
            }
        }
        k.info.fixed_edges=k.fixed.size();k.info.retained_tree_edges=compact.size();
        std::vector<int> map(n,-1);
        for(int u=0;u<C;++u){const int j=ds.root(u);if(map[j]<0)map[j]=k.roots++;}
        for(int u=0;u<C;++u)map[u]=map[ds.root(u)];
        assert(k.roots==int(compact.size())+1);
        for(int u=C;u<n;++u)map[u]=k.roots+(u-C);
        compact.insert(compact.end(),spokes.begin(),spokes.end());
        for(int u=C;u<n;++u)for(int v=u+1;v<n;++v)compact.push_back(edge(u,v));
        std::sort(compact.begin(),compact.end(),less);
        k.incident.resize(b);
        for(auto e:compact){
            const std::uint32_t a=e.u>=C?1u<<(e.u-C):0,L=e.v>=C?1u<<(e.v-C):0;
            const std::uint32_t j=k.edge.size();
            k.edge.push_back({e,map[e.u],map[e.v],a|L});
            assert(map[e.u]!=map[e.v]);
            if(!a&&!L)k.base.push_back(j);
            if(a)k.incident[e.u-C].push_back(j);
            if(L)k.incident[e.v-C].push_back(j);
        }
        k.info.compact_edges=k.edge.size();
        return k;
    }

    Answer slow(std::uint32_t mask)const{
        assert(mask<(1u<<optional));
        Answer out{added,fixed};
        DSU s(roots+optional);int need=roots+std::popcount(mask)-1;
        for(auto e:edge)if(need&&!(e.must&~mask)&&s.join(e.a,e.b)){
            --need;out.edges.push_back(e.e);out.value+=e.e.w;
        }
        assert(!need);
        std::sort(out.edges.begin(),out.edges.end(),[&](auto a,auto b){return earlier(a,b);});
        return out;
    }

    template<class Stop>
    Table tables(Stop stop)const{
        Table t;
        const unsigned count=1u<<optional;
        const int K=roots-1;
        const std::size_t max=std::size_t(count)*(K+optional);
        // Maximum arena count is capped rather than reserving arbitrary memory.
        const std::size_t REF_LIMIT=UINT32_C(32000000);
        t.place.push_back(0);t.arena.insert(t.arena.end(),base.begin(),base.end());
        long double z=added;for(auto j:base)z+=edge[j].e.w;
        t.value.push_back(z);
        if(count==1){t.complete=true;return t;}
        // A caller already out of time doesn't pay for a speculative large arena.
        if(stop())return t;
        t.arena.reserve(std::min(max,REF_LIMIT));t.place.reserve(count);t.value.reserve(count);
        DSU pool(roots+optional);
        for(unsigned S=1;S<count;++S){
            if(stop())return t;
            const unsigned i=std::bit_width(S)-1;
            const unsigned parent=S^(1u<<i);
            const auto& star=incident[i];
            const int prev=K+std::popcount(parent);
            if(t.arena.size()+prev+1>REF_LIMIT)return t;
            unsigned ia=t.place[parent],ea=ia+prev,ib=0;
            const unsigned newplace=t.arena.size();
            int need=prev+1;
            pool.clear();long double v=added;
            while(need){
                while(ib<star.size()&&(edge[star[ib]].must&~S))++ib;
                assert(ia<ea||ib<star.size());
                const bool useB=ia==ea||(ib<star.size()&&star[ib]<t.arena[ia]);
                const auto e=useB?star[ib++]:t.arena[ia++];
                ++t.scans;
                if(pool.join(edge[e].a,edge[e].b)){t.arena.push_back(e);v+=edge[e].e.w;--need;}
            }
            t.place.push_back(newplace);t.value.push_back(v);
        }
        t.complete=true;return t;
    }
    Answer retrieve(const Table& t,std::uint32_t mask)const{
        assert(mask<t.value.size()&&t.place.size()==t.value.size());
        Answer out{t.value[mask],fixed};
        const unsigned p=t.place[mask];
        for(int j=0;j<roots+std::popcount(mask)-1;++j)out.edges.push_back(edge[t.arena[p+j]].e);
        std::sort(out.edges.begin(),out.edges.end(),[&](auto a,auto b){return earlier(a,b);});
        return out;
    }
};
}
#endif
