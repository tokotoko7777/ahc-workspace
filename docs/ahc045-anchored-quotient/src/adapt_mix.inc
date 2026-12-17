            if constexpr(ANCHOR_MODE>=4)if(m.limit<=8&&m.m>1&&final_limit-m.used<=16){
                if(!exchange_generated){
                    exchange_generated=true;
                    auto finish=std::min(m.stop-std::chrono::milliseconds(360),
                                         CutClock::now()+std::chrono::milliseconds(16));
                    if(CutClock::now()+std::chrono::milliseconds(7)<finish){
                        auto T=known;
                        std::vector<int> owners(m.n);
                        for(int h=0;h<m.m;++h)for(int u:group[h])owners[u]=h;
                        for(auto [a,b,c]:tree)T[owners[a]].emplace_back(a,b);
                        assert(T.size()==group.size());
                        exchange_q=anchored045::mix_queries(m,group,T,panel,finish,std::min(12,final_limit-m.used));
                    }
                }
                if constexpr(ANCHOR_MODE!=5)if(exchange_sent<int(exchange_q.size())){
                    Window c;c.city=exchange_q[exchange_sent++];
                    shape(c);
                    auto ret=m.query(c.city,true);
                    ++tail_q;
#ifdef ANCHOR_AUDIT
                    std::cerr<<"ANCHORACTIVE "<<m.used<<' '<<c.city.size();
                    for(int v:c.city)std::cerr<<' '<<v;
                    std::cerr<<'\n';
#endif
                    changed.clear();update(c,ret,&changed);
                    for(int u:c.city)++freq[u];
                    if constexpr(ADAPT_CACHE){
                        dirty.clear();
                        auto notify=[&](int k){
                            if(!dead[k]&&stamp[k]!=tail_q){stamp[k]=tail_q;dirty.push_back(k);}
                        };
                        for(int u:c.city)for(int j:by_city[u])notify(j);
                        for(int e:changed)for(int j:by_cut[e])notify(j);
                        for(int j:dirty)cache[j]=utility(choices[j]);
                    }
                    continue;
                }
            }
