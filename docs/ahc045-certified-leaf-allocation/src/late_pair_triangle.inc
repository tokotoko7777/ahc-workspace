static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known){
    using C=certified_mst::Clock;
    const auto began=C::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(3),began+std::chrono::milliseconds(SB_LATE_MS));
    if(C::now()>=stop)return;
    std::vector<int> a,b;
    for(int h=0;h<m.m;++h)if(g[h].size()==1)a.push_back(h);else if(g[h].size()==2)b.push_back(h);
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
    for(int B:b){
        if(C::now()>=stop)break;
        const int v=g[B][0],w=g[B][1],old=m.edge(v,w);
        std::vector<Triangle> near;
        for(int A:a){
            int u=g[A][0],left=m.edge(u,v),right=m.edge(u,w);
            // Rectangular bounds are honest even before any query.
            const bool lknown=m.upper[left]<m.lower[old]||compare(old,left);
            const bool rknown=m.upper[right]<m.lower[old]||compare(old,right);
            if(lknown||rknown){append({A,B,u,v,w,old,left,right,0,0},lknown,rknown,0);continue;}
            const bool lbad=m.lower[left]>=m.upper[old]||compare(left,old);
            const bool rbad=m.lower[right]>=m.upper[old]||compare(right,old);
            if(lbad&&rbad)continue;
            const float x=lbad?1e9:m.cost[left],y=rbad?1e9:m.cost[right];
            const float close=std::min(x,y),both=std::max(m.cost[left],m.cost[right]);
            const float uncertainty=m.upper[old]-m.lower[old]+m.upper[close==x?left:right]-m.lower[close==x?left:right];
            const float merit=(m.cost[old]-close)+0.24f*(m.cost[old]-both)+0.16f*uncertainty;
            if(merit<-0.12f*m.width)continue;
            near.push_back({A,B,u,v,w,old,left,right,0,merit});
        }
        std::sort(near.begin(),near.end(),[](auto x,auto y){return std::pair{-x.value,x.A}<std::pair{-y.value,y.A};});
        for(int i=0;i<std::min(5,int(near.size()));++i)ask.push_back(near[i]);
    }
    std::vector<int> seen_a(m.m),seen_b(m.m);
    const int initial=m.used, prior=moves.size();
    int left_abs=0;
    auto end_query=std::min(m.budget,m.used+SB_LATE_Q);
    while(m.used<end_query&&!ask.empty()&&C::now()<stop){
        int choice=0;
        auto value=[&](const Triangle& z){return z.value-m.width*(0.12f*seen_a[z.A]+0.19f*seen_b[z.B]);};
        for(int j=1;j<(int)ask.size();++j)if(value(ask[j])>value(ask[choice]))choice=j;
        auto t=ask[choice];
        if(choice+1!=(int)ask.size())ask[choice]=ask.back();
        ask.pop_back();
        ++seen_a[t.A];++seen_b[t.B];
        auto resp=m.query({t.u,t.v,t.w},false,false);
        bool keeps_old=false;
        for(auto [x,y]:resp)keeps_old|=m.edge(x,y)==t.old;
        if(!keeps_old){++left_abs;append(t,true,true,1);}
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
    if constexpr(SB_LATE==1||SB_LATE==3){
        for(int i:chosen){
            auto z=moves[i];
            assert(g[z.A].size()==1&&g[z.B].size()==2&&g[z.A][0]==z.city);
            int j=(g[z.B][0]!=z.in_pair);
            assert(g[z.B][j]==z.in_pair);
            std::swap(g[z.A][0],g[z.B][j]);
            known[z.B].clear();known[z.A].clear();
        }
    }
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<' '<<greedy.size()<<' '
      <<exact.size()<<' '<<chosen.size()<<' '<<sum(greedy)<<' '<<sum(exact)<<' '
      <<std::chrono::duration_cast<std::chrono::nanoseconds>(C::now()-began).count()<<'\n';
#endif
}
