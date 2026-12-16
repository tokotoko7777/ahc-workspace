    auto offer_key=[](const auto& x){
        return std::tuple{-x.score,x.A,x.B,x.in_pair};
    };
    auto exact_plans=[&](int quota,bool constrained){
        std::vector<ahc045_match::Edge> es;
        for(const auto& z:moves)es.push_back({z.A,z.B,std::max<int64_t>(1,std::llround(1024*z.score))});
        auto exact=ahc045_match::solve(m.m,m.m,es,true);
        if(!constrained)return exact;
        int used=0;
        for(int i:exact)used+=g[moves[i].B].size()>2;
        if(used<=quota&&!D2_FORCE_FLOW)return exact; // a globally optimal uncapped solution is feasible
        std::vector<unsigned char> tier(m.m);
        std::vector<ahc045_quota::Edge> ee;ee.reserve(es.size());
        for(auto z:es)ee.push_back({z.l,z.r,z.w});
        for(int h:b)tier[h]=g[h].size()>2;
        return ahc045_quota::match(m.m,m.m,ee,tier,quota);
    };
