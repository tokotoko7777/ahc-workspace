#!/usr/bin/env python3
"""Late full-worker repair: a dropped work edge must cross the actual failed cut."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-reset-safe.cpp').read_text()
a='namespace reset17 {'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_RESET_EJECT
#define AHC017_RESET_EJECT 1
#endif
'''+a)
a='branch=0,cuts=0,growth=0,base_build=0,chosen_late=0;'
assert s.count(a)==1
s=s.replace(a,'branch=0,cuts=0,growth=0,base_build=0,chosen_late=0,eject=0,eject_wins=0,eject_candidates=0,eject_eval=0,eject_cut=0;')
a='    std::vector<::Patch> trial,chosen;'
assert s.count(a)==1
s=s.replace(a,'    std::vector<::Patch> trial,chosen,eject_test,eject_saved;')
a='''        trial(AHC017_PAIR_RESET?n:0),chosen(AHC017_PAIR_RESET?n:0){labels.fill(-1);}'''
b='''        trial(AHC017_PAIR_RESET?n:0),chosen(AHC017_PAIR_RESET?n:0),
        eject_test(AHC017_PAIR_RESET&&AHC017_RESET_EJECT?2*n:0),
        eject_saved(AHC017_PAIR_RESET&&AHC017_RESET_EJECT?2*n:0){labels.fill(-1);}'''
assert s.count(a)==1
s=s.replace(a,b)
a='''            if(d<0){++profile.unplaced;restore();return false;}
            ++size[d];x[e]=days[d];new_cost+=better;'''
b='''            if(d<0){
                if constexpr(AHC017_RESET_EJECT){
                    ++profile.eject;
                    int bestk=-1,bestf=-1;I64 bestq=std::numeric_limits<I64>::max();
                    for(int k=0;k<2&&!expired();++k){
                        const int other=k^1;
                        if(size[other]>=limits[other])continue;
                        // A temporary one-edge closure can only split a
                        // connected donor graph into two components.
                        x[e]=days[k];
                        ::Patch probe;
                        sparse17::ledger(sys,work[k*s.count],days[k],-1,e,probe,stats.update);
                        const bool cut=!probe.connected;
                        profile.eject_cut+=cut;
                        std::array<std::pair<I64,int>,4> pool;for(auto& q:pool)q={-1,-1};
                        for(const auto& spare:items){
                            const int f=spare.edge;
                            if(f==e||x[f]!=days[k])continue;
                            const auto edge=g.e[f];
                            if(cut&&((probe.dist[edge.a]==INF_D)==(probe.dist[edge.b]==INF_D)))continue;
                            ++profile.eject_candidates;
                            // Rank true cut-crossers by sampled-release
                            // potential; exact candidate work follows.
                            I64 q=0;
                            for(int i=0;i<s.count;++i){
                                const auto& t=work[k*s.count+i];
                                int a=edge.a,b=edge.b;if(t.dist[a]>t.dist[b])std::swap(a,b);
                                int slack=std::max(0,t.dist[b]-t.dist[a]-edge.w);
                                q+=I64(slack)*(t.tout[b]-t.tin[b])*s.weight[i];
                            }
                            if(std::pair(q,f)>pool.back()){
                                pool.back()={q,f};
                                std::sort(pool.begin(),pool.end(),std::greater<>());
                            }
                        }
                        for(auto [rank,f]:pool){
                            if(f<0||expired())continue;
                            ++profile.eject_eval;x[f]=days[other];
                            bool legal=true;I64 score=0;
                            for(int side=0;side<2&&legal;++side){
                                const int day=days[side];
                                const int op=side==k?f:-1,cl=side==k?e:f;
                                for(int i=0;i<s.count;++i){
                                    auto& m=eject_test[side*s.count+i];
                                    const auto& t=work[side*s.count+i];
                                    sparse17::ledger(sys,t,day,op,cl,m,stats.update);
                                    if(!m.connected){legal=false;break;}
                                    score+=I64(s.weight[i])*(m.sum-t.sum);
                                }
                            }
                            if(legal&&new_cost+score<baseline&&score<bestq){
                                bestq=score;bestk=k;bestf=f;eject_test.swap(eject_saved);
                            }
                            x[f]=days[k];
                        }
                        x[e]=-1;
                    }
                    if(bestk>=0){
                        ++profile.eject_wins;
                        x[e]=days[bestk];x[bestf]=days[bestk^1];
                        ++size[bestk^1];new_cost+=bestq;
                        for(int j=0;j<2;++j)for(int i=0;i<s.count;++i)
                            sys.commit(work[j*s.count+i],eject_saved[j*s.count+i]);
                        continue;
                    }
                }
                ++profile.unplaced;restore();return false;
            }
            ++size[d];x[e]=days[d];new_cost+=better;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''<<" reset_base="<<rs.base_build<<" reset_gain="<<rs.gain<<' ';'''
b='''<<" reset_base="<<rs.base_build<<" reset_gain="<<rs.gain
             <<" reset_eject="<<rs.eject<<" reset_eject_win="<<rs.eject_wins<<" reset_eject_candidates="<<rs.eject_candidates
             <<" reset_eject_eval="<<rs.eject_eval<<" reset_eject_true_cut="<<rs.eject_cut<<' ';'''
assert s.count(a)==1
s=s.replace(a,b)
(p/'engine-ejection.cpp').write_text(s)
