    void region(Batch& observed,Batch& prior){
        struct Patch {
            std::vector<int> groups, singles;
            std::vector<std::array<int,2>> pairs;
            float val;
        };
        auto started=Clock::now();
        auto end=std::min(stop,started+std::chrono::milliseconds(SB_REGION_MS));
        std::vector<int> eligible,pair_groups;
        for(int j=0;j<m.m;++j)if(g[j].size()<=2){
            eligible.push_back(j);
            if(g[j].size()==2)pair_groups.push_back(j);
        }
        if(pair_groups.size()<2||eligible.size()<4)return;
        auto edgeprice=[&](int a,int b){
            const auto& x=observed.get(a,b);const auto& y=prior.get(a,b);
            const int ns=observed.xy.size(),ps=prior.xy.size();
            return std::llround(1024*(0.74*std::accumulate(x.begin(),x.begin()+ns,0)/ns+
                 0.18*std::accumulate(y.begin(),y.begin()+ps,0)/ps+0.08*est(a,b)));
        };
        std::vector<std::pair<int64_t,int>> anchors;
        for(int j:pair_groups)anchors.emplace_back(-edgeprice(g[j][0],g[j][1]),j);
        std::sort(anchors.begin(),anchors.end());
        std::set<std::vector<int>> seen;
        std::vector<Patch> patches;
        int windows=0;
        for(auto [_,anchor]:anchors){
            if(Clock::now()>=end)break;
            std::vector<std::pair<float,int>> near;
            for(int h:eligible)if(h!=anchor){
                float d=std::numeric_limits<float>::max();
                for(int a:g[anchor])for(int b:g[h])d=std::min(d,est(a,b));
                near.emplace_back(d,h);
            }
            const auto k=std::min(5,int(near.size()));
            std::partial_sort(near.begin(),near.begin()+k,near.end());
            for(int width:{3,5}){
                if(k<width-1||Clock::now()>=end)break;
                std::vector<int> group{anchor};
                for(int i=0;i<width-1;++i)group.push_back(near[i].second);
                std::sort(group.begin(),group.end());
                if(!seen.insert(group).second)continue;
                std::vector<int> ids;
                int count=0;
                for(int h:group){count+=g[h].size()==2;ids.insert(ids.end(),g[h].begin(),g[h].end());}
                if(count<2)continue;
                ++windows;
                std::sort(ids.begin(),ids.end());
                const int n=ids.size();
                std::vector<int64_t> w(n*n);
                for(int a=0;a<n;++a)for(int b=a+1;b<n;++b)w[a*n+b]=edgeprice(ids[a],ids[b]);
                const auto opt=ahc045_pair::min_pairs(n,count,w);
                int64_t orig=0;
                std::array<int,8> delta{};
                for(int h:group)if(g[h].size()==2){
                    orig+=edgeprice(g[h][0],g[h][1]);auto rr=observed.get(g[h][0],g[h][1]);
                    for(int i=0;i<8;++i)delta[i]+=rr[i];
                }
                if(opt.cost>=orig)continue;
                Patch patch{group,{},{},0};
                unsigned used=0;
                for(auto [a,b]:opt.pairs){
                    used|=(1U<<a)|(1U<<b);
                    patch.pairs.push_back({ids[a],ids[b]});
                    auto rr=observed.get(ids[a],ids[b]);
                    for(int i=0;i<8;++i)delta[i]-=rr[i];
                }
                for(int a=0;a<n;++a)if(!(used>>a&1))patch.singles.push_back(ids[a]);
                const int ns=observed.xy.size();
                const double mean=std::accumulate(delta.begin(),delta.begin()+ns,0)/double(ns);
                double spread=0;int positive=0;
                for(int i=0;i<ns;++i){spread+=(delta[i]-mean)*(delta[i]-mean);positive+=delta[i]>0;}
                patch.val=(orig-opt.cost)/1024.0-0.38*std::sqrt(spread)/ns;
                if(positive*2<=ns)patch.val-=0.035*m.width;
                if(patch.val<=0.013*m.width+2)continue;
                patches.push_back(std::move(patch));
            }
        }
        std::stable_sort(patches.begin(),patches.end(),[](const Patch& a,const Patch& b){return a.val>b.val;});
        std::vector<unsigned char> busy(m.m);
        int kept=0;float gain=0;
        for(auto& patch:patches) {
            bool used=false;for(int h:patch.groups)used|=bool(busy[h]);if(used)continue;
            for(int h:patch.groups)busy[h]=1;
            ++kept;gain+=patch.val;
            // Keep original group labels for any exactly unchanged pair and singleton.
            auto assign=[&](auto pools,int count){
                std::vector<int> other;
                for(int h:patch.groups)if((int)g[h].size()==count){
                    for(int i=0;i<(int)pools.size();++i)
                        if(pools[i][0]>=0&&std::is_permutation(g[h].begin(),g[h].end(),pools[i].begin(),pools[i].end())){
                            pools[i][0]=-1;goto found;
                        }
                    other.push_back(h);
                    found:;
                }
                int index=0;
                for(auto v:pools)if(v[0]>=0){
                    int h=other.at(index++);known[h].clear();g[h].assign(v.begin(),v.end());
                }
                assert(index==int(other.size()));
            };
            if constexpr(SB_REGION==1){
                assign(patch.pairs,2);
                std::vector<std::array<int,1>> s;
                for(int a:patch.singles)s.push_back({a});assign(s,1);
            }
        }
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"PAIRREGION "<<eligible.size()<<' '<<windows<<' '<<patches.size()<<' '
          <<kept<<' '<<gain<<' '<<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-started).count()<<'\n';
#endif
    }
