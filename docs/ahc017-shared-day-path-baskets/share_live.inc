namespace share17 {
int old_label(const Window& w,int k){
    for(int d=0;d<w.q;++d)if((w.old[d]>>k)&1)return w.date[d];
    assert(false);return -1;
}
struct WindowTransaction{
    const Window& w;
    std::vector<int>& x;
    std::array<int,4> actual{};
    WindowTransaction(const Window& w,std::vector<int>& labels):w(w),x(labels){
        for(int k=0;k<w.n;++k){actual[k]=x[w.edge[k]];assert(actual[k]==old_label(w,k));}
    }
    ~WindowTransaction(){for(int k=0;k<w.n;++k)x[w.edge[k]]=actual[k];}
    void mask(int d,unsigned bits)const{
        for(int k=0;k<w.n;++k)x[w.edge[k]]=(bits>>k&1u)?w.date[d]:-1;
    }
};
I64 single_release_floor(const Graph& g,const Sites& s,const Tree* trees,int e){
    const auto p=g.e[e];I64 ret=0;
    for(int i=0;i<s.count;++i){
        const int edge_slack=std::max(0,std::abs(trees[i].dist[p.a]-trees[i].dist[p.b])-p.w);
        ret-=I64(g.n)*s.weight[i]*edge_slack;
    }
    return ret;
}
struct LocalCost {
    Distances& system;
    const Sites& sites;
    const Window& w;
    const std::vector<Tree>& old;
    const WindowTransaction& tx;
    UpdateStats& stats;
    TP stop;
    bool limit=true;
    bool live_stats=true;
    Table init()const{
        Table result;
        for(int j=0;j<w.q;++j){
            const int d=w.date[j];
            auto& tab=result[j];
            I64 floor[4]{};
            for(int k=0;k<w.n;++k)if(w.old[j]>>k&1)
                floor[k]=single_release_floor(system.g,sites,old.data()+d*sites.count,w.edge[k]);
            for(unsigned k=0;k<=w.full();++k){
                I64 bound=0;
                for(unsigned z=unsigned(w.old[j])&~k;z;z&=z-1)bound+=floor[__builtin_ctz(z)];
                tab[k]={bound,INF,false};
            }
            tab[w.old[j]]={0,0,true};
        }
        return result;
    }
    std::optional<I64> value(int j,unsigned mask,::Patch* output=nullptr){
        assert(w.valid(j,mask));
        const int d=w.date[j];
        const unsigned prev=w.old[j];
        if(prev==mask)return 0;
        int opens[4],closes[4],no=0,nc=0;
        for(unsigned b=prev&~mask;b;b&=b-1)opens[no++]=w.edge[__builtin_ctz(b)];
        for(unsigned b=mask&~prev;b;b&=b-1)closes[nc++]=w.edge[__builtin_ctz(b)];
        tx.mask(j,mask);
        ::Patch scratch;
        I64 gain=0;
        if(live_stats)++profile.actual_day_costs;
        for(int i=0;i<sites.count;++i){
            if(limit&&(i&3)==0&&SearchClock::now()>=stop)return std::nullopt;
            if(live_stats)++profile.root_calls;
            auto& z=output?output[i]:scratch;
            const auto& sr=old[d*sites.count+i];
            if(no<=1&&nc<=1)
                sparse17::ledger(system,sr,d,no?opens[0]:-1,nc?closes[0]:-1,z,stats);
            else bundle17::update(system,sr,d,opens,no,closes,nc,z,stats);
            if(!z.connected){if(live_stats)++profile.closed;return INF;}
            gain+=I64(sites.weight[i])*(z.sum-sr.sum);
        }
        return gain;
    }
};
static int sample(const bundle17::Bucket& index,int day,const Window& w,SearchRng& rng){
    const auto& s=index.lists[day];if(s.empty())return -1;
    const int from=rng.next()%s.size();
    for(int i=0;i<std::min(8,int(s.size()));++i){
        const int e=s[(from+i)%s.size()];
        if(std::find(w.edge.begin(),w.edge.begin()+w.n,e)==w.edge.begin()+w.n)return e;
    }
    return -1;
}
static int overlap(const Window& w,const Graph& g,const Sites& sites,const std::vector<Tree>& cache,
                   int day,int e){
    const auto a=g.e[e];
    I64 value=0;
    for(int k=0;k<sites.count;++k){
        const auto& tree=cache[day*sites.count+k];
        const int v=tree.parent[a.a]==e?a.a:tree.parent[a.b]==e?a.b:-1;
        if(v<0)continue;
        for(int j=0;j<w.n;++j){
            const auto b=g.e[w.edge[j]];
            const int u=tree.parent[b.a]==w.edge[j]?b.a:tree.parent[b.b]==w.edge[j]?b.b:-1;
            if(u<0)continue;
            const int intersect=std::min(tree.tout[u],tree.tout[v])-std::max(tree.tin[u],tree.tin[v]);
            if(intersect>0)value+=I64(intersect)*sites.weight[k];
        }
    }
    return int(std::min<I64>(value,std::numeric_limits<int>::max()));
}
Window choose(const Roads& r,const Graph& g,const Sites& sites,const std::vector<Tree>& cache,
              const std::vector<int>& x,const std::vector<int>& load,const bundle17::Bucket& index,
              const sparse17::Price& guide,const Proposal& p,SearchRng& rng,int shape){
    Window w;
    if(p.da==p.db||p.da<0||p.db<0)return w;
    w.date[w.q++]=p.da;w.date[w.q++]=p.db;
    auto add=[&](int e){
        if(e<0||std::find(w.edge.begin(),w.edge.begin()+w.n,e)!=w.edge.begin()+w.n)return;
        w.edge[w.n++]=e;
    };
    add(p.a);if(p.swap)add(p.b);
    if(w.n==1)add(sample(index,p.db,w,rng));
    for(int pass=0;pass<8&&w.n<AHC017_SHARE_M;++pass){
        const int d=w.date[pass&1];
        int winner=-1;
        if(shape){
            I64 best=-1;
            std::array<std::pair<int,int>,16> candidates{};int nc=0;
            auto offer=[&](int e,int type){
                if(e<0||x[e]!=d||std::find(w.edge.begin(),w.edge.begin()+w.n,e)!=w.edge.begin()+w.n)return;
                for(int i=0;i<nc;++i)if(candidates[i].first==e)return;
                if(nc<int(candidates.size()))candidates[nc++]={e,type};
            };
            for(int k=0;k<3;++k)offer(sample(index,d,w,rng),0);
            for(int i=0;i<w.n;++i){
                auto p=g.e[w.edge[i]];
                for(int v:{p.a,p.b}){
                    const int deg=g.off[v+1]-g.off[v];
                    for(int j=0;j<std::min(4,deg);++j){
                        const auto e=g.adj[g.off[v]+(j+int(rng.next()%deg))%deg].id;
                        offer(e,1);
                    }
                }
            }
            for(int i=0;i<nc;++i){
                const auto [e,near]=candidates[i];
                const I64 just=std::min<I64>(1'000'000,guide.open_gain(d,e));
                const I64 shared=overlap(w,g,sites,cache,d,e);
                const I64 q=shape==1?near*I64(2'000'000)+just:shared*I64(200)+just+near;
                if(q>best){best=q;winner=e;}
            }
        }else winner=sample(index,d,w,rng);
        add(winner);
    }
    if(w.n<3){w.q=0;return w;}
    if constexpr(AHC017_SHARE_D>=3){
        int target=-1;I64 best=std::numeric_limits<I64>::max();
        for(int i=0;i<6;++i){
            const int d=rng.next()%r.d;
            if(d==p.da||d==p.db||load[d]>=r.k)continue;
            I64 price=0;
            for(int k=0;k<w.n;++k)price+=guide.close_risk(d,w.edge[k]);
            if(price<best){best=price;target=d;}
        }
        if(target>=0)w.date[w.q++]=target;
    }
    for(int j=0;j<w.q;++j){
        int d=w.date[j];
        for(int k=0;k<w.n;++k)if(x[w.edge[k]]==d)w.old[j]|=1<<k;
        w.room[j]=r.k-load[d]+__builtin_popcount(unsigned(w.old[j]));
        w.allowed[j]=w.full();
    }
    return w;
}
struct Live {
    std::vector<::Patch> saved;
    SearchRng rng{0x714a8b2ce8175f4bull};
    explicit Live(int n):saved(AHC017_SHARE?AHC017_SHARE_D*n:0) {}
    bool attempt(const Roads& r,const Graph& g,const Sites& sites,std::vector<Tree>& tree,Distances& sys,
        const sparse17::Price& guide,std::vector<int>& x,std::vector<int>& load,bundle17::Bucket& index,
        std::vector<unsigned>& timestamp,const Proposal& p,TP stop,SearchStats& stats,I64& cost,
        std::vector<int>& best){
        ++profile.trigger;
        const Window w=choose(r,g,sites,tree,x,load,index,guide,p,rng,AHC017_SHARE_PICK);
        if(!w.q){++profile.no_menu;return false;}
        ++profile.proposal;
        Plan plan;
        {
            WindowTransaction tx(w,x);
            LocalCost local{sys,sites,w,tree,tx,stats.update,stop,!AHC017_FIXED_PROPOSALS,true};
            auto t=local.init();
            plan=refine(w,t,AHC017_SHARE_MOVE,AHC017_SHARE_BUDGET,AHC017_SHARE_LAZY!=0,[&](int d,unsigned mask){
                return local.value(d,mask);
            });
            if(plan.value>=0){++profile.no_safe;return false;}
            I64 sum=0;
            for(int j=0;j<w.q;++j)if(plan.group[j]!=unsigned(w.old[j])){
                auto z=local.value(j,plan.group[j],saved.data()+j*sites.count);
                if(!z){++profile.expired;return false;}
                assert(*z<INF);
                sum+=*z;
            }
            assert(sum==plan.value);
        }
        if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop){++profile.expired;return false;}
        bundle17::Set z;
        std::array<int,4> next{};
        for(int d=0;d<w.q;++d)for(unsigned b=plan.group[d];b;b&=b-1)next[__builtin_ctz(b)]=w.date[d];
        for(int k=0;k<w.n;++k){
            int e=w.edge[k],old=x[e];
            if(old!=next[k])z.add(e,old,next[k]);
        }
        assert(z.count>=1&&z.count==plan.moves);
        for(int k=0;k<w.n;++k)for(int j=0;j<k;++j)if(next[k]==next[j]&&x[w.edge[k]]!=x[w.edge[j]])
            ++profile.same_day_pair;
        z.apply(x);index.move(z);
        for(int d=0;d<w.q;++d)if(plan.group[d]!=unsigned(w.old[d])){
            const int date=w.date[d];
            load[date]+=__builtin_popcount(plan.group[d])-__builtin_popcount(unsigned(w.old[d]));
            assert(load[date]>=0&&load[date]<=r.k);
            ++timestamp[date];
            for(int i=0;i<sites.count;++i)sys.commit(tree[date*sites.count+i],saved[d*sites.count+i]);
        }
        ++profile.commits;profile.used_multiple+=z.count>1;profile.retimed+=z.count;
        profile.gain-=plan.value;++stats.accepted;cost+=plan.value;best=x;
        return true;
    }
};
}
