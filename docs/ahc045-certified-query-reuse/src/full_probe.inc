        if constexpr(D2_UNION>0){
            int B=t.B;
            const auto& G=g[B];
            if(G.size()>=3&&G.size()+1<=size_t(m.limit)){
                if constexpr(D2_UNION>=2){
                    if(G.size()+2<=size_t(m.limit)){
                        int c=-1;
                        for(int i=0;i<(int)ask.size();++i)if(ask[i].B==B&&ask[i].A!=t.A)
                            if(c<0||value(ask[i])>value(ask[c]))c=i;
                        if(c>=0&&value(ask[c])>=-0.16f*m.width)take(c);
                    }
                }
                auto union_set=G;
                for(auto z:pack)union_set.push_back(z.u);
                assert(union_set.size()<=size_t(m.limit));
                if constexpr(D2_UNION_AUDIT_ASSERT){
                    auto copy=union_set;std::sort(copy.begin(),copy.end());
                    assert(std::adjacent_find(copy.begin(),copy.end())==copy.end());
                }
                ++seen_b[B];
                auto R=m.query(union_set,false,false);
                ++full_questions;full_two+=pack.size()==2;
                std::array<int,15> deg{},par{};
                for(auto [a,b]:R){
                    int A=std::find(union_set.begin(),union_set.end(),a)-union_set.begin();
                    int B=std::find(union_set.begin(),union_set.end(),b)-union_set.begin();
                    assert(A<(int)union_set.size()&&B<(int)union_set.size());
                    ++deg[A];++deg[B];par[A]=b;par[B]=a;
                }
                double old=0;
                for(auto [a,b]:known[B])old+=m.cost[m.edge(a,b)];
                auto cache=[&](int l,int i,int j,int z,bool pair){
                    const int a=pack[i].A, u=pack[i].u, w=union_set[l];
                    assert(deg[l]==1&&par[l]==u);
                    const int a2=pair?pack[j].A:-1;
                    const int u2=pair?pack[j].u:-1;
                    const int w2=pair?union_set[z]:-1;
                    const int base_drop=pair?w2:pack.size()==2?pack[i^1].u:-1;
                    if(base_drop>=0)assert(deg[z]==1&&union_set[z]==base_drop&&w!=base_drop&&par[l]!=base_drop&&par[z]!=w);
                    assert(l<(int)G.size());
                    double now=0;
                    Edges edges;edges.reserve(G.size()-1);
                    for(auto [v,k]:R)if(v!=w&&k!=w&&v!=base_drop&&k!=base_drop){
                        edges.emplace_back(v,k);now+=m.cost[m.edge(v,k)];
                    }
                    assert(edges.size()+1==G.size());
                    // Original canonical MST + the very same leaf attachment edge(s)
                    // was a valid tree on the larger query. Cancel those edges after
                    // the query; deleting leaves also preserves canonical edge order.
                    const float merit=std::max(0.0,old-now)+1;
                    const int id=full_cache.size();
                    full_cache.push_back({a,B,u,w,a2,u2,w2,m.used,std::move(edges),merit});
                    if(pair)combo.push_back(id);else moves.push_back({a,B,u,w,2,merit,id});
                };
                std::vector<int> first[2];
                for(int l=0;l<(int)G.size();++l)if(deg[l]==1)
                    for(int i=0;i<(int)pack.size();++i)if(par[l]==pack[i].u)first[i].push_back(l);
                if(pack.size()==1){
                    for(int l:first[0])cache(l,0,0,-1,false);
                }else{
                    for(int i=0;i<2;++i){
                        int extra=int(G.size())+(i^1);
                        if(deg[extra]==1)for(int l:first[i])cache(l,i,i^1,extra,false);
                    }
                    if constexpr(D2_UNION>=2)
                        for(int l:first[0])for(int r:first[1])cache(l,0,1,r,true);
                }
                continue;
            }
        }
