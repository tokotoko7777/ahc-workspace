    // A separate route-intent arm. An optimistic weighted route through the
    // public grid is a proposal, never a claimed forced path or score gain.
    // Compare policy continuations on the same opponent worlds and clocks.
    struct RegionPlan {
        int goal=-1,trial=-1,first=-1,steps=0;
        std::array<uint8_t,100> back{};
    };
    long long route_turns=0,route_roots=0,route_choices=0,route_steps=0;
    RegionPlan route;
    static constexpr int route_inf=120;
    using DMap=std::array<uint8_t,100>;
    int entry_cost(const Compact& b,int p,int a) const {
        return b.owner[a]==p?0:b.owner[a]==8?1:b.level[a];
    }
    DMap route_dist(const Compact& b,int p,int source,bool rev) const {
        DMap d;d.fill(route_inf);d[source]=0;
        using E=std::pair<int,int>;
        std::priority_queue<E,std::vector<E>,std::greater<E>> q;
        q.emplace(0,source);
        while(!q.empty()){
            const auto [w,a]=q.top();q.pop();
            if(d[a]!=w)continue;
            for(int u:adjacent[a]){
                const int v=w+entry_cost(b,p,rev?a:u);
                if(v<d[u]){
                    d[u]=v;q.emplace(v,u);
                }
            }
        }
        return d;
    }
    RegionPlan make_region_plan(const Compact& b,
                                const std::vector<std::pair<double,int>>& ranked,
                                int turn) const {
        RegionPlan r;
        if(M<=2||turn>=T/3||ranked.size()<2)return r;
        const auto us=route_dist(b,0,b.piece[0],false);
        DMap their;their.fill(route_inf);
        if constexpr(REGION!=3)for(int p=1;p<M;++p){
            const auto m=route_dist(b,p,b.piece[p],false);
            for(int j=0;j<100;++j)their[j]=std::min(their[j],m[j]);
        }
        // Two adjacent values approximate a usable basin rather than a
        // single-cell trap. Median can tolerate occasional distinct spikes.
        std::array<int,100> value=V;
        std::nth_element(value.begin(),value.begin()+50,value.end());
        const auto rootflags=legal(b,0);
        RegionPlan best;
        double best_value=0;
        for(int a=0;a<100;++a){
            if(b.owner[a]==0||us[a]<2||us[a]>6||V[a]<=value[50])continue;
            if constexpr(REGION!=3){
                if(their[a]<us[a]-1)continue;
            }
            int x=0,y=0;
            for(int u:adjacent[a]){
                if(V[u]>x)y=x,x=V[u];else if(V[u]>y)y=V[u];
            }
            const double h=(V[a]+(x+y)*.5)/(us[a]+1.);
            if(h<=best_value)continue;
            const auto back=route_dist(b,0,a,true);
            for(const auto& [priority,c]:ranked){
                (void)priority;
                if(!(rootflags&bit(c))||b.owner[c]==0||entry_cost(b,0,c)!=1)continue;
                if(int(back[c])+1!=us[a])continue;
                best={a,-1,c,us[a],back};
                best_value=h;
                break;
            }
        }
        return best;
    }
    int advance_region(const Compact& b,const std::array<Greedy,8>& foe) const {
        const Mask cc=connected(b,0),reach=legal(b,0);
        if(cc&bit(route.goal))return -1;
        int rem=route_inf;
        for(Mask q=cc;q;)rem=std::min(rem,int(route.back[pull(q)]));
        int best=-1,d0=rem,contact=M;
        for(Mask q=reach&~b.mine[0];q;){
            const int a=pull(q),dist=route.back[a];
            if(dist>=rem||!(b.unclaimed&bit(a))&&!(b.one&bit(a)))continue;
            int seen=0;
            for(int p=1;p<M;++p)seen+=bool(foe[p].legal_mask&bit(a));
            if(best<0||std::tuple{dist,seen,-V[a],a}<std::tuple{d0,contact,-V[best],best})
                best=a,d0=dist,contact=seen;
        }
        return best;
    }
