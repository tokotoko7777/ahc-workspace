    // Produce connected edge-disjoint patches of the same predicted tree;
    // boundary vertices may occur in both patches. They give independent
    // local proofs and cover large groups without concentrating every
    // question on their high-degree centres.
    void tileWarm(int end_use){
        int big=0;for(int s:m.sizes)if(s>m.limit)big+=s-1;
        const int limit=m.limit-1;
        if(m.limit>6||big*5<3*(m.n-m.m)||end_use-m.used<16)return;
        auto start=CutClock::now();
        const auto cap=std::min(start+std::chrono::milliseconds(40),m.stop-std::chrono::milliseconds(420));
        if(start>=cap)return;
        std::vector<std::vector<std::pair<int,int>>> adj(m.n);
        struct Tile{std::vector<int> nodes;float rho;};
        std::vector<Tile> bank;
        int total=0,planned=0,short0=0;
        auto w=[&](int a,int b){
            int e=m.edge(a,b);
            return m.cost[e]+.35f*(m.upper[e]-m.lower[e]);
        };
        auto finish=[&](Tile z){
            std::sort(z.nodes.begin(),z.nodes.end());
            assert(std::adjacent_find(z.nodes.begin(),z.nodes.end())==z.nodes.end());
            if(z.nodes.size()<3){short0+=z.nodes.size()-1;return;}
            planned+=z.nodes.size()-1;
            bank.push_back(std::move(z));
        };
        for(int h=0;h<m.m&&CutClock::now()<cap;++h)if(int(group[h].size())>m.limit){
            const auto prim=m.mst(group[h],true).second;
            assert(prim.size()+1==group[h].size());total+=prim.size();
            for(auto [a,b]:prim){adj[a].emplace_back(b,0);adj[b].emplace_back(a,0);}
            auto go=[&](auto&& self,int u,int p)->Tile{
                std::vector<Tile> bins,branches;
                for(auto [v,_]:adj[u])if(v!=p){
                    auto t=self(self,v,u);t.rho+=w(u,v);
                    assert(t.nodes.size()<=size_t(limit));
                    branches.push_back(std::move(t));
                }
                std::sort(branches.begin(),branches.end(),[](auto& a,auto& b){
                    return std::tuple{-int(a.nodes.size()),-a.rho,a.nodes.front()}<
                           std::tuple{-int(b.nodes.size()),-b.rho,b.nodes.front()};
                });
                for(auto& b:branches){
                    const int z=b.nodes.size();
                    auto it=std::find_if(bins.begin(),bins.end(),[&](const auto& t){return int(t.nodes.size())+z<=limit+1;});
                    if(it==bins.end()){
                        b.nodes.push_back(u);bins.push_back(std::move(b));
                    }else{
                        it->nodes.insert(it->nodes.end(),b.nodes.begin(),b.nodes.end());it->rho+=b.rho;
                    }
                }
                int i=-1;
                for(int j=0;j<int(bins.size());++j)if(bins[j].nodes.size()<=size_t(limit)&&
                    (i<0||std::pair{bins[j].nodes.size(),bins[j].rho}<std::pair{bins[i].nodes.size(),bins[i].rho}))i=j;
                Tile o{{u},0};
                for(int j=0;j<int(bins.size());++j){
                    if(j==i)o=std::move(bins[j]);else finish(std::move(bins[j]));
                }
                return o;
            };
            int root=*std::min_element(group[h].begin(),group[h].end(),[&](int a,int b){
                return std::pair{-int(adj[a].size()),a}<std::pair{-int(adj[b].size()),b};
            });
            finish(go(go,root,-1));
        }
        assert(total==planned+short0);
        std::sort(bank.begin(),bank.end(),[](auto& a,auto& b){
            return std::tuple{-a.rho,-int(a.nodes.size()),a.nodes}<std::tuple{-b.rho,-int(b.nodes.size()),b.nodes};
        });
        std::set<std::vector<int>> asked;
        for(auto& r:m.qf_tape){auto z=r.cities;std::sort(z.begin(),z.end());asked.insert(std::move(z));}
        std::set<std::vector<int>> emitted;
        int q=0,hit=0;
        for(auto& t:bank){
            if(m.used>=end_use||CutClock::now()>=cap)break;
            if(asked.contains(t.nodes))continue;
            auto r=m.query(t.nodes,true);
            for(auto e:r)if(std::none_of(adj[e.first].begin(),adj[e.first].end(),[&](auto a){return a.first==e.second;}))++hit;
            for(int u:t.nodes)++freq[u];
            emitted.insert(t.nodes);asked.insert(t.nodes);seen.insert(t.nodes);++q;
        }
        for(int i=int(windows.size())-1;i>=0;--i)if(emitted.contains(windows[i])){
            if(i!=int(windows.size())-1)windows[i]=std::move(windows.back());
            windows.pop_back();
        }
#ifdef QFLOW_AUDIT
        std::cerr<<"QFTILE "<<q<<' '<<hit<<' '<<bank.size()<<' '<<planned<<' '<<total<<' '
                 <<std::chrono::duration_cast<std::chrono::microseconds>(CutClock::now()-start).count()<<'\n';
#endif
    }
