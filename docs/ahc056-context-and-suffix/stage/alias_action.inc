                if(aliasMode&&id>=0&&map.stamp[slot]==map.epoch){
                    if(aliasMode>0&&aliasLink[id]>=0){
                        int bestId=id,score=previous_quality(i,v,previous,a.rules[id].q,a.rules[id].c);
                        for(int j=aliasLink[id],k=1;j>=0&&k++<8;j=aliasLink[j]){
                            const int z=previous_quality(i,v,previous,a.rules[j].q,a.rules[j].c);
                            if(z>score)score=z,bestId=j;
                        }
                        aliasUse+=bestId!=id;id=bestId;
                    }
                    if(i>=3&&previous!=v){
                        const auto chosen=a.rules[id];
                        const int earlier=a.initial[previous],dir=p.dirs[i-1];
                        if(!existing(earlier,chosen.q,dir)){
                            ++aliasMissing;
                            vector<pair<int,int>> opt;
                            auto test_q=[&](int q){
                                if(q==chosen.q||load[q]>=cap||!existing(earlier,q,dir))return;
                                if(probe.fresh(i,q,load[q])<2)return;
                                opt.emplace_back(load[q],q);
                            };
                            for(int q=0;q<Q;++q)test_q(q);
                            if(!opt.empty()){
                                ++aliasEligible;
                                sort(opt.begin(),opt.end());
                                const auto base=project056(p,a,load,map,by_signature,open,all_next,aliasLink,
                                                          i,id,-1,aliasDepth,cap);
                                for(int k=0;k<min(3,int(opt.size()));++k){
                                    const int q=opt[k].second;
                                    ++aliasCompared;
                                    auto z=project056(p,a,load,map,by_signature,open,all_next,aliasLink,
                                                      i,id,q,aliasDepth,cap);
                                    if(z.fail||z.peak>base.peak||(!base.fail&&z.rows>=base.rows))continue;
                                    if(aliasQ<0||tie(z.rows,z.peak,q)<tie(chosenProjection.rows,chosenProjection.peak,aliasQ)){
                                        chosenProjection=z;aliasQ=q;
                                    }
                                }
                                if(aliasQ>=0){++aliasWitness;aliasPredicted+=base.rows-chosenProjection.rows;}
                                if(aliasMode<0)aliasQ=-1;
                                if(aliasQ>=0){++aliasAdded;id=-1;}
                            }
                        }
                    }
                }
