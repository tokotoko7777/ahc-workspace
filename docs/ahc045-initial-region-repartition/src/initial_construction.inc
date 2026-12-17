// Public rectangle inputs and incumbent's estimated weights only.
namespace initial_construction045 {
using G=std::vector<std::vector<int>>;
using Clock=certified_mst::Clock;
inline int64_t projection(const Box& x,int d){
    static constexpr int ax[]{1,0,1,1,2,2,1,1},ay[]{0,1,1,-1,1,-1,2,-2};
    return ax[d]*int64_t(x.x())+ay[d]*int64_t(x.y());
}
inline double dense_mst(const std::vector<float>& w,int n,std::span<const int> ids){
    auto K=int(ids.size());
    assert(K>=1&&K<=800);
    if(K==1)return 0;
    if(K==2)return w[ids[0]*n+ids[1]];
    if(K==3){
        double a=w[ids[0]*n+ids[1]],b=w[ids[1]*n+ids[2]],c=w[ids[0]*n+ids[2]];
        return a+b+c-std::max({a,b,c});
    }
    float ks[800];unsigned char used[800];
    std::fill_n(ks,K,1e20f);std::fill_n(used,K,0);ks[0]=0;
    double sum=0;
    for(int a=0;a<K;++a){
        int here=-1;
        for(int b=0;b<K;++b)if(!used[b]&&(here<0||ks[b]<ks[here]))here=b;
        sum+=ks[here];used[here]=1;
        auto* row=w.data()+n*ids[here];
        for(int b=0;b<K;++b)if(!used[b]&&row[ids[b]]<ks[b])ks[b]=row[ids[b]];
    }
    return sum;
}
// Divisive spatial family; quota order and orientation diversify the whole build,
// rather than changing only the order of incumbent contiguous Hilbert buckets.
inline double alternative_build(const Model& m,const std::vector<float>& w,G& g,Clock::time_point stop){
    auto total=[&](const G& C){double s=0;for(auto& x:C)s+=dense_mst(w,m.n,x);return s;};
    const double old=total(g);double best=old;
    std::uint64_t gen=0x81f7ad3a7ce55b2aULL;
    auto draw=[&](unsigned n){gen^=gen<<13;gen^=gen>>7;gen^=gen<<17;return unsigned((gen>>1)%n);};
    std::vector<int> all(m.n),slots(m.m);
    std::vector<int> solitary,pair_slots;
    std::vector<float> regret;
    struct PairEdge{float c;int a,b;};
    std::vector<PairEdge> pair_pool;
    if constexpr(IR_GLOBAL>0){
        for(int i=0;i<m.m;++i){
            if(m.sizes[i]==1)solitary.push_back(i);
            if(m.sizes[i]==2)pair_slots.push_back(i);
        }
        regret.resize(m.n);
        for(int u=0;u<m.n;++u){
            std::array<std::pair<float,int>,5> first;
            first.fill({1e20f,-1});
            for(int v=0;v<m.n;++v)if(v!=u){
                std::pair<float,int> z={w[u*m.n+v],v};
                if(z>=first.back())continue;
                for(auto& e:first)if(z<e)std::swap(z,e);
            }
            regret[u]=0.75f*first[0].first+0.25f*first[1].first;
            if constexpr(IR_GLOBAL>=2)
                for(auto [e,v]:first)if(v>=0)pair_pool.push_back({e,u,v});
        }
        if constexpr(IR_GLOBAL>=2){
            std::sort(pair_pool.begin(),pair_pool.end(),[](auto a,auto b){
                return std::tuple{a.c,a.a,a.b}<std::tuple{b.c,b.a,b.b};
            });
        }
    }
    int done=0;
    for(int mode=0;mode<IR_BUILD_TRIALS&&(IR_FIXED||Clock::now()<stop);++mode){
        all.resize(m.n);slots.resize(m.m);
        std::iota(all.begin(),all.end(),0);std::iota(slots.begin(),slots.end(),0);
        if(m.m>1&&mode%5==0)std::stable_sort(slots.begin(),slots.end(),[&](int a,int b){return m.sizes[a]<m.sizes[b];});
        else if(m.m>1&&mode%5==1)std::stable_sort(slots.begin(),slots.end(),[&](int a,int b){return m.sizes[a]>m.sizes[b];});
        else if(m.m>1)for(int j=m.m;j>1;--j)std::swap(slots[j-1],slots[draw(j)]);
        G next(m.m);
        if constexpr(IR_GLOBAL>0)if(mode%3!=0){
            std::vector<unsigned char> fixed_city(m.n),fixed_slot(m.m);
            // Prefill singleton quota using an isolation score and solve other
            // capacity slots spatially on the residual population. Some builds
            // leave all slots to the earlier hierarchical parent instead.
            if(!solitary.empty()){
                std::vector<std::pair<float,int>> D;
                for(int i:all){
                    const float offset=(int(draw(2048))-1024)*(mode%4)*m.width/30720.0f;
                    D.emplace_back(regret[i]+offset,i);
                }
                std::partial_sort(D.begin(),D.begin()+solitary.size(),D.end(),std::greater<>{});
                for(size_t j=0;j<solitary.size();++j){
                    int k=solitary[j],v=D[j].second;
                    next[k]={v};fixed_slot[k]=fixed_city[v]=1;
                }
            }
            if constexpr(IR_GLOBAL>=2)if(mode%3==2&&!pair_slots.empty()){
                size_t at=0;
                for(auto [value,x,y]:pair_pool){
                    if(at>=pair_slots.size())break;
                    if(fixed_city[x]||fixed_city[y])continue;
                    int a=pair_slots[at++];
                    next[a]={x,y};fixed_slot[a]=1;fixed_city[x]=fixed_city[y]=1;
                }
                if(at<pair_slots.size()){
                    std::vector<int> free;
                    for(int x:all)if(!fixed_city[x])free.push_back(x);
                    for(size_t j=0;at<pair_slots.size();j+=2){
                        assert(j+1<free.size());
                        int a=pair_slots[at++],x=free[j],y=free[j+1];
                        next[a]={x,y};fixed_slot[a]=1;fixed_city[x]=fixed_city[y]=1;
                    }
                }
            }
            all.erase(std::remove_if(all.begin(),all.end(),[&](int x){return fixed_city[x];}),all.end());
            slots.erase(std::remove_if(slots.begin(),slots.end(),[&](int x){return fixed_slot[x];}),slots.end());
        }
        auto build=[&](auto&& rec,int l,int r,int a,int b,int depth)->void{
            if(a+1==b){next[slots[a]]={all.begin()+l,all.begin()+r};return;}
            int n=r-l,take=0,i=a;
            while(i+1<b && (i==a||std::abs(2*(take+m.sizes[slots[i]])-n)<=std::abs(2*take-n)))
                take+=m.sizes[slots[i++]];
            assert(a<i&&i<b&&0<take&&take<n);
            std::array<int64_t,8> spread{};
            for(int d=0;d<8;++d){
                auto lo=std::numeric_limits<int64_t>::max(),hi=-lo;
                for(int j=l;j<r;++j){auto x=projection(m.pos[all[j]],d);lo=std::min(lo,x);hi=std::max(hi,x);}
                constexpr int norm[]{100,100,141,141,224,224,224,224};
                spread[d]=(hi-lo)*1000/norm[d];
            }
            int dir=std::max_element(spread.begin(),spread.end())-spread.begin();
            if(mode%5>=2){
                auto u=spread;u[dir]=-1;
                int near=std::max_element(u.begin(),u.end())-u.begin();
                if(u[near]*3>spread[dir]*2&&((mode+depth)%3==0))dir=near;
            }
            bool reverse=(mode+depth)%2;
            auto less=[&](int u,int v){
                auto p=projection(m.pos[u],dir),q=projection(m.pos[v],dir);
                return reverse?std::pair{-p,u}<std::pair{-q,v}:std::pair{p,u}<std::pair{q,v};
            };
            std::nth_element(all.begin()+l,all.begin()+l+take,all.begin()+r,less);
            rec(rec,l,l+take,a,i,depth+1);
            rec(rec,l+take,r,i,b,depth+1);
        };
        if(!slots.empty())build(build,0,all.size(),0,slots.size(),0);
        else assert(all.empty());
        ++done;
        double z=total(next);
        if(z<best){best=z;g=std::move(next);}
    }
#ifdef IR_AUDIT
    std::cerr<<"IRBUILD "<<done<<' '<<old<<' '<<best<<'\n';
#endif
    return old-best;
}

struct RegionStats {
    int attempts=0,small=0,ordered=0,committed=0,via_small=0,via_order=0,moved=0,mst_calls=0,states=0,max_union=0;
    int64_t mst_work=0;
    double gain=0;
};
struct Candidate{
    G groups;
    double cost=std::numeric_limits<double>::infinity();
    bool exact=false;
};
// A block is either exhaustively re-partitioned (small) or jointly optimized
// over the size sequence along several geometric and tree-based orders (large).
inline Candidate block(const Model& m,const std::vector<float>& w,std::vector<int> nodes,
                       const std::vector<int>& sz,RegionStats& d,Clock::time_point stop,uint64_t seed,
                       std::vector<Candidate>* alternatives=nullptr){
    const int n=nodes.size(),k=sz.size();
    Candidate best;
    auto record=[&](const Candidate& c){
        if(!alternatives)return;
        auto z=c;
        for(auto& g:z.groups)std::sort(g.begin(),g.end());
        for(const auto& a:*alternatives)if(z.groups==a.groups)return;
        alternatives->push_back(std::move(z));
        std::sort(alternatives->begin(),alternatives->end(),[](const auto& a,const auto& b){return a.cost<b.cost;});
        if(alternatives->size()>IR_PANEL_K)alternatives->pop_back();
    };
    if(n<=IR_EXACT_MAX){
        ++d.small;
        auto edge=[&](int a,int b){return w[nodes[a]*m.n+nodes[b]];};
        std::vector<double> c;
        quota_region::Partition r;
        if constexpr(IR_FAST){c=quota_region::subset_msts_half(n,edge);r=quota_region::exact_masks_fast(n,sz,c);}
        else{c=quota_region::all_subset_msts(n,edge);r=quota_region::exact_masks(n,sz,c);}
        ++d.mst_calls;d.states+=r.evaluations;d.mst_work+=int64_t(n)*(1u<<n);
        best.cost=r.score;best.groups.resize(k);best.exact=true;
        for(int a=0;a<k;++a)for(unsigned j=r.masks[a];j;j&=j-1)best.groups[a].push_back(nodes[std::countr_zero(j)]);
        record(best);return best;
    }
    if(n>IR_MAX_REGION_N)return best;
    ++d.ordered;
    std::vector<int> unique=sz;
    std::sort(unique.begin(),unique.end());
    unique.erase(std::unique(unique.begin(),unique.end()),unique.end());
    std::array<std::vector<double>,8> memo;
    for(int j=0;j<(int)unique.size();++j)memo[j].resize(n+1);
    auto attempt=[&](const std::vector<int>& order){
        for(int j=0;j<(int)unique.size();++j)std::fill(memo[j].begin(),memo[j].end(),-1);
        auto fn=[&](int a,int b){
            auto j=std::lower_bound(unique.begin(),unique.end(),b)-unique.begin();
            auto& old=memo[j][a];
            if(old<0){
                old=dense_mst(w,m.n,std::span(order.data()+a,size_t(b)));
                ++d.mst_calls;d.mst_work+=int64_t(b)*b;
            }
            return old;
        };
        auto cost=quota_region::ordered(sz,fn);
        d.states+=cost.evaluations;
        if(cost.score<best.cost||alternatives){
            auto t=order.begin();G a(k);
            for(int i=0;i<k;++i){int j=cost.slots[i];a[j]={t,t+sz[j]};t+=sz[j];}
            assert(t==order.end());
            Candidate next{std::move(a),cost.score,false};
            record(next);
            if(next.cost<best.cost)best=std::move(next);
        }
    };
    std::vector<int> order=nodes;
    for(int i=0;i<IR_ORDERS&&(IR_FIXED||Clock::now()<stop);++i){
        const int axis=(seed+i*3)%8;
        std::sort(order.begin(),order.end(),[&](int a,int b){
            return std::pair{projection(m.pos[a],axis),a}<std::pair{projection(m.pos[b],axis),b};
        });
        attempt(order);
    }
    if(IR_TREE_ORDER&&(IR_FIXED||Clock::now()<stop)){
        // An order following a local metric tree can express zigzag boundaries
        // that cannot be cut by any of the projected coordinate orders above.
        std::vector<int> parent(n,-1);
        std::vector<float> best(n,1e20f);
        std::vector<unsigned char> seen(n);best[seed%n]=0;
        std::vector<std::vector<int>> adj(n);
        for(int k=0;k<n;++k){
            int u=-1;
            for(int v=0;v<n;++v)if(!seen[v]&&(u<0||best[v]<best[u]))u=v;
            seen[u]=1;
            if(parent[u]>=0)adj[parent[u]].push_back(u);
            for(int v=0;v<n;++v)if(!seen[v]){
                auto z=w[nodes[u]*m.n+nodes[v]];
                if(z<best[v])best[v]=z,parent[v]=u;
            }
        }
        order.clear();
        auto dfs=[&](auto&& go,int u)->void{
            order.push_back(nodes[u]);
            std::sort(adj[u].begin(),adj[u].end(),[&](int a,int b){return
                std::pair{projection(m.pos[nodes[a]],seed%8),nodes[a]}<
                std::pair{projection(m.pos[nodes[b]],seed%8),nodes[b]};});
            for(int v:adj[u])go(go,v);
        };
        dfs(dfs,seed%n);
        assert(int(order.size())==n);
        d.mst_work+=int64_t(n)*n;
        attempt(order);
    }
    return best;
}
} // public-only
