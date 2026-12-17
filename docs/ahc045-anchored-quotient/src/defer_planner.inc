            if constexpr(ANCHOR_MODE>=7)if(m.limit>=4&&m.limit<=8&&m.m>=20&&!tree.empty()&&final_limit-m.used<=6){
                // Capture real, useful original windows, never dummy questions.
                std::vector<int> pending=active;
                const int want=final_limit-m.used;
                std::stable_sort(pending.begin(),pending.end(),[&](int a,int b){
                    return std::pair(-utility(choices[a]),a)<std::pair(-utility(choices[b]),b);
                });
                std::set<std::vector<int>> already;
                for(const auto& r:m.qf_tape){
                    auto c=r.cities;std::sort(c.begin(),c.end());already.insert(std::move(c));
                }
                for(int q:pending){
                    const auto& win=choices[q];
                    if(!already.insert(win.city).second)continue;
                    m.deferred.push_back(win.city);
                    if(int(m.deferred.size())==want)break;
                }
                if(int(m.deferred.size())==want){
#ifdef ANCHOR_AUDIT
                    std::cerr<<"ANCHORDEBT "<<m.used<<' '<<want<<'\n';
#endif
                    m.anchor_keep=36;
                    break;
                }
                m.deferred.clear();
            }
