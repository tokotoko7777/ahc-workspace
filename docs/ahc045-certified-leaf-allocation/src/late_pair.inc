static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known){
    using C=certified_mst::Clock;
    const auto began=C::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(3),began+std::chrono::milliseconds(SB_LATE_MS));
    if(C::now()>=stop)return;
    std::vector<int> a,b;
    for(int h=0;h<m.m;++h)if(g[h].size()==1)a.push_back(h);else if(g[h].size()==2||(SB_LATE_LEAVES&&(g[h].size()<=size_t(m.limit)||SB_LATE_BIG)&&!known[h].empty()))b.push_back(h);
    if(a.empty()||b.empty())return;
    auto ix=m.inequalities;std::sort(ix.begin(),ix.end());ix.erase(std::unique(ix.begin(),ix.end()),ix.end());
    struct Triangle{int A,B,u,v,w,old,left,right,r;float value;};
    struct Offer{int A,B,city,in_pair,why;float score;};
    std::vector<Offer> moves;
    std::vector<Triangle> ask;
    auto compare=[&](int x,int y){return std::binary_search(ix.begin(),ix.end(),std::pair{x,y});};
    auto append=[&](const Triangle& t,bool left,bool right,int why){
        const float curr=m.cost[t.old];
        if(left||right){
            int v=left&&(!right||m.cost[t.left]<=m.cost[t.right])?t.w:t.v;
            int k=v==t.w?t.left:t.right;
            // All these offers are proved non-worsening. A positive ranking signal may
            // come from the canonical witness when calibrated distances are tied.
            const float merit=std::max(0.0f,curr-m.cost[k])+1.0f;
            moves.push_back({t.A,t.B,t.u,v,why,merit});
        }
    };
    bool can_use_larger=false;
    for(int B:b){
        if(C::now()>=stop)break;
        const bool pair=g[B].size()==2;
        can_use_larger|=!pair&&g[B].size()<=size_t(m.limit);
        std::vector<std::pair<int,int>> endpoints;
        if(pair)endpoints.emplace_back(g[B][0],g[B][1]);
        else {
            std::vector<int> degree(m.n);
            for(auto [x,y]:known[B]){++degree[x];++degree[y];}
            for(auto [x,y]:known[B]){
                if(degree[x]==1)endpoints.emplace_back(y,x);
                if(degree[y]==1)endpoints.emplace_back(x,y);
            }
        }
        std::vector<Triangle> near;
        for(auto [v,w]:endpoints){
        if(C::now()>=stop)break;
        const int old=m.edge(v,w);
        for(int A:a){
            int u=g[A][0],left=m.edge(u,v),right=m.edge(u,w);
            // Rectangular bounds are honest even before any query.
            const bool lknown=m.upper[left]<m.lower[old]||compare(old,left);
            const bool rknown=pair&&(m.upper[right]<m.lower[old]||compare(old,right));
            if(lknown||rknown){append({A,B,u,v,w,old,left,right,0,0},lknown,rknown,0);continue;}
            const bool lbad=m.lower[left]>=m.upper[old]||compare(left,old);
            const bool rbad=!pair||m.lower[right]>=m.upper[old]||compare(right,old);
            if(lbad&&rbad)continue;
            const float x=lbad?1e9:m.cost[left],y=rbad?1e9:m.cost[right];
            const float close=std::min(x,y),both=std::max(m.cost[left],m.cost[right]);
            const float uncertainty=m.upper[old]-m.lower[old]+m.upper[close==x?left:right]-m.lower[close==x?left:right];
            const float merit=(m.cost[old]-close)+0.24f*(m.cost[old]-both)+0.16f*uncertainty;
            if(merit<-0.12f*m.width)continue;
            near.push_back({A,B,u,v,w,old,left,right,0,merit});
        }
        }
        std::sort(near.begin(),near.end(),[](auto x,auto y){
            return std::tuple{-x.value,x.A,x.v,x.w}<std::tuple{-y.value,y.A,y.v,y.w};});
        for(int i=0;i<std::min(pair?5:8,int(near.size()));++i)ask.push_back(near[i]);
    }
    std::vector<int> seen_a(m.m),seen_b(m.m);
    const int initial=m.used, prior=moves.size();
    int left_abs=0;
    const int end_total=std::min(m.budget,m.used+SB_LATE_Q);
    const int reserve=can_use_larger?std::min(16,(end_total-m.used)/5):0;
    const int end_query=end_total-reserve;
    while(m.used<end_query&&!ask.empty()&&C::now()<stop){
        int choice=0;
        auto value=[&](const Triangle& z){return z.value-m.width*(0.12f*seen_a[z.A]+0.19f*seen_b[z.B]);};
        for(int j=1;j<(int)ask.size();++j)if(value(ask[j])>value(ask[choice]))choice=j;
        std::vector<Triangle> pack;
        auto take=[&](int i){
            auto z=ask[i];pack.push_back(z);++seen_a[z.A];
            if(i+1!=(int)ask.size())ask[i]=ask.back();ask.pop_back();
        };
        take(choice);
        const auto t=pack.front();
        const int k=std::min({m.limit-2,SB_LATE_PACK,5});
        while((int)pack.size()<k){
            int a=-1;
            for(int i=0;i<(int)ask.size();++i)if(ask[i].B==t.B&&ask[i].v==t.v&&ask[i].w==t.w)
                if(a<0||value(ask[i])>value(ask[a]))a=i;
            if(a<0||value(ask[a])<-0.16f*m.width)break;
            take(a);
        }
        ++seen_b[t.B];
        std::vector<int> vertices{t.v,t.w};
        for(auto z:pack)vertices.push_back(z.u);
        auto resp=m.query(vertices,false,false);
        std::array<std::vector<int>,8> adj;
        for(auto [x,y]:resp){
            int i=std::find(vertices.begin(),vertices.end(),x)-vertices.begin();
            int j=std::find(vertices.begin(),vertices.end(),y)-vertices.begin();
            assert(i<(int)vertices.size()&&j<(int)vertices.size());
            adj[i].push_back(j);adj[j].push_back(i);
        }
        int par[8];std::fill(par,par+8,-1);
        auto dfs=[&](auto&& rec,int i,int p)->void{
            par[i]=p;for(auto j:adj[i])if(j!=p)rec(rec,j,i);
        };
        dfs(dfs,0,-2);
        assert(par[1]>=0);
        if(par[1]!=0){
            int last=par[1],first=last;
            while(par[first]!=0)first=par[first];
            assert(first>=2&&last>=2);
            ++left_abs;
            if(g[t.B].size()>2)append(pack[first-2],true,false,1);
            else if(first==last)append(pack[first-2],true,true,1);
            else {append(pack[first-2],true,false,1);append(pack[last-2],false,true,1);}
        }
    }
    if(moves.empty()){
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<" 0 0 0\n";
#endif
        return;
    }
    // A fresh clock check guards the optimizer when little wall time is left.
    if(C::now()>=m.stop-std::chrono::milliseconds(1))return;
    std::sort(moves.begin(),moves.end(),[](const auto& x,const auto& y){
        return std::tuple{-x.score,x.A,x.B,x.in_pair}<std::tuple{-y.score,y.A,y.B,y.in_pair};
    });
    std::vector<ahc045_match::Edge> edges;
    std::vector<int> greedy;std::vector<unsigned char> busy(m.m);
    for(int i=0;i<(int)moves.size();++i){
        auto& z=moves[i];
        edges.push_back({z.A,z.B,std::max<int64_t>(1,std::llround(1024*z.score))});
        if(!busy[z.A]&&!busy[z.B]){busy[z.A]=busy[z.B]=1;greedy.push_back(i);}
    }
    auto exact=ahc045_match::solve(m.m,m.m,edges,true);
    auto sum=[&](const std::vector<int>& r){
        int64_t z=0;for(int i:r)z+=edges[i].w;return z;
    };
    assert(sum(exact)>=sum(greedy));
    const std::vector<int>& chosen=SB_LATE==3?greedy:exact;
    int applied=0,certs=0;
    for(int i:chosen){
        auto z=moves[i];
        assert(g[z.A].size()==1&&g[z.A][0]==z.city);
        int j=std::find(g[z.B].begin(),g[z.B].end(),z.in_pair)-g[z.B].begin();
        assert(j<(int)g[z.B].size());
        const bool pair=g[z.B].size()==2;
        Edges replacement;
        if(!pair&&g[z.B].size()<=size_t(m.limit)){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;
            auto trial=g[z.B];trial[j]=z.city;
            // Membership changes only after its own full MST query. In the shadow,
            // perform the same query but leave memberships and all tree outputs unchanged.
            replacement=m.query(trial,false,false);++certs;
        }else if(!pair){
            assert(SB_LATE_BIG);
            replacement=known[z.B];
            int found=0;
            for(auto& [a,b]:replacement)if(a==z.in_pair){a=z.city;++found;}
                else if(b==z.in_pair){b=z.city;++found;}
            assert(found==1);
        }
        if constexpr(SB_LATE==1||SB_LATE==3){
#ifdef AHC045_DIAGNOSTIC
            std::cerr<<"LATEACTION "<<z.A<<' '<<z.B<<' '<<z.city<<' '<<z.in_pair<<' '
                     <<g[z.B].size()<<' '<<z.why<<'\n';
#endif
            std::swap(g[z.A][0],g[z.B][j]);
            known[z.B]=std::move(replacement);known[z.A].clear();++applied;
        }
    }
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<' '<<greedy.size()<<' '
      <<exact.size()<<' '<<chosen.size()<<' '<<sum(greedy)<<' '<<sum(exact)<<' '
      <<std::chrono::duration_cast<std::chrono::nanoseconds>(C::now()-began).count()<<' '
      <<applied<<' '<<certs<<'\n';
#endif
}
