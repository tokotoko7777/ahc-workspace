namespace ghost17 {
// A second, disjoint integration grid. It checks only transactions surviving
// the main search; the exact stored distances are updated only on acceptance.
struct Gate {
    static constexpr int CAP=12;
    const Graph& g;
    Sites roots;
    Distances& system;
    std::vector<Tree> state;
    std::vector<::Patch> patch;
    int tried=0,reject=0,updated=0,bad=0;
    UpdateStats details;
    I64 rejected_gain=0,accepted_gain=0,nanos=0;
    explicit Gate(const Graph& graph,Distances& sys):g(graph),system(sys){}
    bool initialize(const std::vector<std::pair<int,int>>& xy,const Sites& train,TP stop){
        const int n=g.n;
        int ds[MAXV],group[MAXV];
        std::fill_n(ds,n,INF_D);
        auto squared=[&](int u,int v){
            const int x=xy[u].first-xy[v].first,y=xy[u].second-xy[v].second;
            return x*x+y*y;
        };
        // The first secondary site is on a boundary of the primary grid;
        // later sites cover secondary geometry rather than shadowing medoids.
        int pick=-1,width=-1;
        for(int u=0;u<n;++u)if(!train.taken[u]){
            int d=INF_D;
            for(int j=0;j<train.count;++j)d=std::min(d,squared(u,train.source[j]));
            if(d>width){pick=u;width=d;}
        }
        if(pick<0)return false;
        for(int j=0;j<CAP&&pick>=0;++j){
            roots.add(pick);
            for(int u=0;u<n;++u){
                const int d=squared(u,pick);
                if(d<ds[u]){ds[u]=d;group[u]=j;}
            }
            pick=-1;
            for(int u=0;u<n;++u)if(!train.taken[u]&&!roots.taken[u]&&(pick<0||ds[u]>ds[pick]))pick=u;
        }
        if(roots.count<2)return false;
        for(int u=0;u<n;++u)++roots.weight[group[u]];
        state.resize(g.d*roots.count);patch.resize(2*roots.count);
        for(int d=0;d<g.d;++d)for(int i=0;i<roots.count;++i)
            if(SearchClock::now()>=stop||!system.initialize(state[d*roots.count+i],roots.source[i],d))return false;
        return true;
    }
    bool favorable(const int date[2],const int opens[2],const int closes[2],I64 primary){
        ++tried;
        const auto begin=SearchClock::now();
        I64 secondary=0;
        for(int i=0;i<roots.count;++i)for(int j=0;j<2;++j){
            const auto& t=state[date[j]*roots.count+i];
            auto& p=patch[2*i+j];
            sparse17::ledger(system,t,date[j],opens[j],closes[j],p,details);
            if(!p.connected){++bad;return false;}
            secondary+=I64(roots.weight[i])*(p.sum-t.sum);
        }
        nanos+=(SearchClock::now()-begin).count();
        if(primary+secondary>=0){
            ++reject;rejected_gain+=secondary;
            return false;
        }
        accepted_gain-=primary+secondary;
        return true;
    }
    void accept(const int d[2]){
        ++updated;
        for(int i=0;i<roots.count;++i)for(int j=0;j<2;++j)
            system.commit(state[d[j]*roots.count+i],patch[2*i+j]);
    }
};
}
