static void terminal_reuse_cuts(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known,
                               const std::vector<unsigned char>& exclude){
    using Clock=certified_mst::Clock;using Mask=uint32_t;
    if(m.limit<4)return;
    const auto begin=Clock::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(4),begin+std::chrono::milliseconds(10));
    std::vector<int> owner(m.n,-1);
    for(int a=0;a<m.m;++a)for(int x:g[a])owner[x]=a;
    std::vector<unsigned char> seen(size_t(m.m)*m.m);
    std::vector<unsigned char> cnt(m.m);
    std::vector<int> whole,touched;
    struct Offer{
        int a,b,qi,x,y;
        std::vector<int> A,B;
        Edges tree_a,tree_b;
        float merit;
    };
    std::vector<Offer> offers;
    int overlap=0,exact=0,superset=0;
    std::vector<std::pair<int,int>> local;
    std::vector<int> ids;
    std::vector<int> index(m.n,-1);
    for(const auto& obs:m.cut_tape){
        if(Clock::now()>=stop)break;
        whole.clear();touched.clear();
        for(int x:obs.cities){
            int a=owner[x];assert(a>=0);
            if(!cnt[a]++)touched.push_back(a);
            if(cnt[a]==g[a].size()&&cnt[a]>=2&&(exclude.empty()||!exclude[a]))whole.push_back(a);
        }
        for(int a:touched)cnt[a]=0;
        std::sort(whole.begin(),whole.end());
        for(int i=0;i<int(whole.size());++i)for(int j=i+1;j<int(whole.size());++j){
            const int a=whole[i],b=whole[j];
            const int na=g[a].size();
            const auto key=size_t(a)*m.m+b;
            if(seen[key])continue;
            assert(size_t(na+g[b].size())<=obs.cities.size()&&obs.cities.size()<=size_t(m.limit));
            ++overlap;
            ids.assign(g[a].begin(),g[a].end());ids.insert(ids.end(),g[b].begin(),g[b].end());
            for(int k=0;k<int(ids.size());++k)index[ids[k]]=k;
            local.clear();
            std::array<int,14> edge_idx;
            for(int k=0;k<int(obs.tree.size());++k){
                const auto [x,y]=obs.tree[k];
                if(index[x]<0||index[y]<0)continue;
                edge_idx[local.size()]=k;
                local.emplace_back(index[x],index[y]);
            }
            for(int x:ids)index[x]=-1;
            // The answer is a tree: n−1 internal edges means induced connectivity.
            if(local.size()+1!=ids.size())continue;
            seen[key]=1;++exact;superset+=ids.size()<obs.cities.size();
            auto opts=ahc045_treecut_flat::options(ids.size(),na,local);
            if(opts.empty())continue;
            const Mask old=(Mask(1)<<na)-1;
            auto compare=[&](auto cut){
                auto [x,y]=obs.tree[edge_idx[cut.edge]];
                return std::tuple{m.cost[m.edge(x,y)],-std::popcount(cut.a^old),-cut.edge};
            };
            auto opt=*std::max_element(opts.begin(),opts.end(),[&](auto x,auto y){return compare(x)<compare(y);});
            auto [x,y]=obs.tree[edge_idx[opt.edge]];
            Offer z{a,b,obs.id,x,y,{}, {}, {}, {},0};
            for(int j=0;j<int(ids.size());++j)((opt.a>>j&1)?z.A:z.B).push_back(ids[j]);
            double now=0,base=0;
            auto orig=[&](int h){
                if(g[h].size()==2)return double(m.cost[m.edge(g[h][0],g[h][1])]);
                assert(known[h].size()+1==g[h].size());
                double price=0;for(auto [u,v]:known[h])price+=m.cost[m.edge(u,v)];
                return price;
            };
            base=orig(a)+orig(b);
            for(int j=0;j<int(local.size());++j)if(j!=opt.edge){
                auto [x0,y0]=local[j];assert((opt.a>>x0&1)==(opt.a>>y0&1));
                const auto [u,v]=obs.tree[edge_idx[j]];
                ((opt.a>>x0&1)?z.tree_a:z.tree_b).emplace_back(u,v);
                now+=m.cost[m.edge(u,v)];
            }
            assert(z.A.size()==g[a].size()&&z.B.size()==g[b].size());
            assert(z.tree_a.size()+1==z.A.size()&&z.tree_b.size()+1==z.B.size());
            z.merit=float(std::max(0.0,base-now));
            offers.push_back(std::move(z));
        }
    }
    std::sort(offers.begin(),offers.end(),[](const auto& a,const auto& b){
        return std::tuple{-a.merit,a.a,a.b,a.qi}<std::tuple{-b.merit,b.a,b.b,b.qi};
    });
    std::vector<unsigned char> used(m.m);
    int actions=0;
    for(auto& z:offers){
        if(used[z.a]||used[z.b])continue;
        if(Clock::now()>=stop)break;
        used[z.a]=used[z.b]=1;++actions;
        if constexpr(D2_REUSE==1){
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
            std::cerr<<"D2REUSE "<<z.a<<' '<<z.b<<' '<<z.qi<<' '<<z.x<<' '<<z.y<<' '<<g[z.a].size();
            for(int k:g[z.a])std::cerr<<' '<<k;std::cerr<<'\n';
#endif
            g[z.a]=std::move(z.A);g[z.b]=std::move(z.B);
            known[z.a]=std::move(z.tree_a);known[z.b]=std::move(z.tree_b);
        }
    }
#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2REUSERS "<<m.cut_tape.size()<<' '<<overlap<<' '<<exact<<' '<<superset<<' '
             <<offers.size()<<' '<<actions<<' '<<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-begin).count()<<'\n';
#endif
}
