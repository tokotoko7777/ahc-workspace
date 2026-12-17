from pathlib import Path
from hashlib import sha256
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
assert sha256(s.encode()).hexdigest()=="109d86a9f078d6da54b9fe40da204e63f955bce377cad3bf5dbc0e833ef85b6b"
def one(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
prolog="""// Independent public-only initial grouping experiments for AHC045.
#ifndef IR_SCOPE
#define IR_SCOPE 0
#endif
#ifndef IR_FAST
#define IR_FAST 0
#endif
#ifndef IR_STOP_AT_GROUP
#define IR_STOP_AT_GROUP 0
#endif
#ifndef IR_EARLY
#define IR_EARLY 0
#endif
#ifndef IR_EARLY_CAP
#define IR_EARLY_CAP 64
#endif
#ifndef IR_EARLY_FIT_MS
#define IR_EARLY_FIT_MS 78
#endif
#ifndef IR_GUIDE
#define IR_GUIDE 0
#endif
#ifndef IR_GLOBAL
#define IR_GLOBAL 0
#endif
#ifndef IR_PANEL
#define IR_PANEL 0
#endif
#ifndef IR_PANEL_K
#define IR_PANEL_K 4
#endif
#ifndef IR_MODE
#define IR_MODE 0
#endif
#ifndef IR_FIXED
#define IR_FIXED 0
#endif
#ifndef IR_WARM_MOVES
#define IR_WARM_MOVES 7500
#endif
#ifndef IR_EXTRA_MOVES
#define IR_EXTRA_MOVES 10000
#endif
#ifndef IR_REGIONS
#define IR_REGIONS 460
#endif
#ifndef IR_STAGE_MS
#define IR_STAGE_MS 170
#endif
#ifndef IR_EXACT_MAX
#define IR_EXACT_MAX 12
#endif
#ifndef IR_MAX_REGION_N
#define IR_MAX_REGION_N 280
#endif
#ifndef IR_ORDERS
#define IR_ORDERS 4
#endif
#ifndef IR_TREE_ORDER
#define IR_TREE_ORDER 1
#endif
#ifndef IR_BUILD_TRIALS
#define IR_BUILD_TRIALS 36
#endif
#ifndef IR_BUILD_MS
#define IR_BUILD_MS 85
#endif
"""
s=prolog+s
header=(p.parent/'proposal/region_mst_dp.hpp').read_text().replace('#pragma once\n','')
header+='\n'+(p.parent/'proposal/region_mst_fast.hpp').read_text().replace('#pragma once\n','').replace('#include "region_mst_dp.hpp"\n','')
one('#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n'+header)
IR=(p/'initial_construction.inc').read_text()
IR=IR.replace('struct Candidate{',(p/'panel.inc').read_text()+'\nstruct Candidate{',1)
one('struct PriorRegroup {',IR+'\n'+(p/'early_observation.inc').read_text()+'\nstruct PriorRegroup {')
one('    void matrix(){','    void matrix(const EarlyObservation045* early=nullptr){\n        std::vector<float> not_learned;\n        if(early)not_learned.resize(w.size());')
one('''            w[a*n+b]=w[b*n+a]=dist;
        }
    }
    T mst''','''            if(early)not_learned[a*n+b]=not_learned[b*n+a]=dist;
            if(early && (early->seen[a]||early->seen[b])){
                const int e=a*n+b;
                const bool both=early->seen[a]&&early->seen[b];
                double expect=0;
                for(const auto& s:early->panel){
                    const int dx=s[a][0]-s[b][0],dy=s[a][1]-s[b][1];
                    expect+=std::sqrt(double(dx*dx+dy*dy));
                }
                if(!early->panel.empty()){
                    const double gain=both?0.68:0.36;
                    dist=float((1-gain)*dist+gain*expect/early->panel.size());
                }
                if(m.hit[e])dist=std::max(m.lower[e],0.90f*dist);
                dist=std::clamp(dist,m.lower[e],m.upper[e]);
            }
            w[a*n+b]=w[b*n+a]=dist;
        }
        if(early&&early->used>0){
            project_bounded_order(w,m.lower,m.upper,m.inequalities,6);
            for(int a=0;a<n;++a)for(int b=0;b<a;++b)w[a*n+b]=w[b*n+a];
        }
        if constexpr(IR_EARLY==2)if(early)w.swap(not_learned);
    }
    T mst''')
one('std::pair<int,int> refine(std::vector<std::vector<int>>& groups) {','std::pair<int,int> refine(std::vector<std::vector<int>>& groups,const EarlyObservation045* early=nullptr) {')
one('    auto group=model.groups();','''    auto group=model.groups();
    EarlyObservation045 early;
    if constexpr(IR_EARLY>0){
        int near_queryable=0;
        for(int k:model.sizes)if(k>=2&&k<=model.limit)near_queryable+=k;
        const bool use=!IR_SCOPE||2*near_queryable>=model.n;
#ifdef IR_AUDIT
        std::cerr<<"IRSCOPE "<<near_queryable<<' '<<use<<'\\n';
#endif
        if(use)early=initial_observe(model,group);
    }''')
one('position_model.refine(group);','position_model.refine(group,IR_EARLY>0&&early.used?&early:nullptr);')
one('''        matrix();
        for(int i=0;i<m.m;++i){''','''        const auto group_started=C::now();
        matrix(early);
        if constexpr(IR_MODE==2||IR_MODE==5)
            initial_construction045::alternative_build(m,w,groups,std::min(deadline,C::now()+std::chrono::milliseconds(IR_BUILD_MS)));
        for(int i=0;i<m.m;++i){''')
one('''        int accepted=0,tried=0,stable=0;
        for(int iter=0;iter<SB_TERMINAL_INIT_TRIALS&&(iter%16||C::now()<deadline);++iter){''','''        int accepted=0,tried=0,stable=0;
        const auto warm=IR_MODE==0||IR_MODE==2?deadline:deadline-std::chrono::milliseconds(IR_STAGE_MS);
        auto single=[&](int iter){
''')
one('''            if(b<0)continue;
            int B=where[b];if(A==B)continue;
            if(groups[A].size()==1&&groups[B].size()==1)continue;''','''            if(b<0)return;
            int B=where[b];if(A==B)return;
            if(groups[A].size()==1&&groups[B].size()==1)return;''')
one('''            }else if(++stable>=SB_TERMINAL_INIT_STALE&&tried>=4500)break;
        }
        return {tried,accepted};''','''            }else ++stable;
        };
        for(int iter=0;iter<(IR_FIXED?IR_WARM_MOVES:SB_TERMINAL_INIT_TRIALS)&&(IR_FIXED||iter%16||C::now()<warm);++iter){
            single(iter);
            if(stable>=SB_TERMINAL_INIT_STALE&&tried>=4500)break;
        }
        int warm_tried=tried,warm_accepted=accepted;
        double before=0;for(auto& t:tree)before+=t.total;
        initial_construction045::RegionStats d;
        std::unique_ptr<initial_construction045::PublicPanel> panel;
        int panel_compared=0,panel_changed=0,panel_rejected=0,panel_candidates=0;
        const auto second_started=C::now();
        const auto end=std::min(deadline,second_started+std::chrono::milliseconds(IR_STAGE_MS));
        if constexpr(IR_MODE==3){
            // Same allowance as regional repartition. Extra exact single-swap
            // work and occasionally a true kick followed by more greedy repair.
            auto champion=groups;double champion_cost=before;
            for(int j=0;j<(IR_FIXED?IR_EXTRA_MOVES:SB_TERMINAL_INIT_TRIALS)&&(IR_FIXED||j%16||C::now()<end);++j){
                single(j);
                if(j%128==0||stable>=1350){
                    double z=0;for(auto& t:tree)z+=t.total;
                    if(z+0.005<champion_cost)champion_cost=z,champion=groups;
                    if(stable>=1350){
                        // Reset acceptance streak; let extra strong probes differ
                        // from the deterministic warm pass even when it converged.
                        stable=0;
                        int a=pick(n),A=where[a],b=near[a][pick(near[a].size())],B=where[b];
                        if(A!=B){
                            auto x=removeThenInsert(groups[A],tree[A],a,b),y=removeThenInsert(groups[B],tree[B],b,a);
                            if(x.total+y.total-tree[A].total-tree[B].total < 0.035*m.width){
                                std::swap(groups[A][index[a]],groups[B][index[b]]);
                                std::swap(where[a],where[b]);std::swap(index[a],index[b]);
                                tree[A]=std::move(x);tree[B]=std::move(y);
                            }
                        }
                    }
                }
            }
            double z=0;for(auto& t:tree)z+=t.total;
            if(z>champion_cost+0.005){
                groups=std::move(champion);
                for(int i=0;i<m.m;++i){
                    tree[i]=mst(groups[i]);
                    for(int j=0;j<(int)groups[i].size();++j)where[groups[i][j]]=i,index[groups[i][j]]=j;
                }
            }
        }
        if constexpr(IR_MODE==1||IR_MODE==4||IR_MODE==5){
            if constexpr(IR_PANEL>0)panel=std::make_unique<initial_construction045::PublicPanel>(m,w);
            struct Seed{float opportunity;int a,b;};
            std::vector<Seed> frontier;
            int guide_try=0,guide_accepted=0;
            auto rebuild=[&]{
                frontier.clear();
                std::vector<float> outer(n);
                for(int i=0;i<n;++i){
                    outer[i]=1e9f;
                    for(int j:near[i])if(where[i]!=where[j]){outer[i]=w[i*n+j];break;}
                }
                for(int i=0;i<m.m;++i) for(auto e:tree[i].edges)
                    frontier.push_back({e.w-std::min(outer[e.a],outer[e.b]),e.a,e.b});
                const int K=std::min<int>(112,frontier.size());
                std::partial_sort(frontier.begin(),frontier.begin()+K,frontier.end(),[](auto a,auto b){
                    return std::tuple{-a.opportunity,a.a,a.b}<std::tuple{-b.opportunity,b.a,b.b};});
                frontier.resize(K);
            };
            for(int step=0;step<IR_REGIONS&&(IR_FIXED||C::now()<end);++step){
                int a=pick(n),other=-1;
                if constexpr(IR_GUIDE>0){
                    if(step%32==0)rebuild();
                    if(step%3!=0&&!frontier.empty()){
                        auto z=frontier[pick(frontier.size())];
                        if(where[z.a]==where[z.b]){
                            a=z.a;other=z.b;
                        }
                    }
                }
                const bool guided=other>=0;
                const int A=where[a];
                std::vector<int> regions{A},nodes;
                int total=groups[A].size();
                const int target=2+(step%5!=0)+(step%4==2)+(IR_GUIDE>0&&guided&&step%5==2);
                for(int j=0;j<19&&(int)regions.size()<target;++j){
                    int pivot=(guided&&j%4==0)?other:(j%2?a:groups[regions[pick(regions.size())]][0]);
                    int x=near[pivot][pick(near[pivot].size())],B=where[x];
                    if(std::find(regions.begin(),regions.end(),B)!=regions.end())continue;
                    int t=groups[B].size();
                    if(total+t>IR_MAX_REGION_N)continue;
                    regions.push_back(B);total+=t;
                }
                if(regions.size()<2)continue;
                double old=0;std::vector<int> sizes;
                for(int i:regions){
                    old+=tree[i].total;
                    nodes.insert(nodes.end(),groups[i].begin(),groups[i].end());
                    sizes.push_back(groups[i].size());
                }
                if(old<=0.005)continue;
                ++d.attempts;guide_try+=guided;d.max_union=std::max(d.max_union,total);
                std::vector<initial_construction045::Candidate> short_list;
                auto ans=initial_construction045::block(m,w,std::move(nodes),sizes,d,end,random,IR_PANEL?&short_list:nullptr);
                const auto pre_panel=ans.cost;
                if constexpr(IR_PANEL>0){
                    int small=0;
                    for(int k:sizes)small+=k<=m.limit&&k>=2;
                    if(small&&!short_list.empty()&&(IR_FIXED||C::now()<end)){
                        initial_construction045::G current;
                        for(int i:regions)current.push_back(groups[i]);
                        const double price0=panel->expectation(current);
                        double wins=price0;
                        const initial_construction045::Candidate* choice=nullptr;
                        ++panel_compared;
                        for(const auto& next:short_list){
                            double v=panel->expectation(next.groups);++panel_candidates;
                            if(v+0.005<wins){wins=v;choice=&next;}
                        }
                        const bool diff=choice?std::abs(choice->cost-pre_panel)>0.004:pre_panel+0.005<old;
                        panel_changed+=diff;panel_rejected+=!choice&&pre_panel+0.005<old;
                        if constexpr(IR_PANEL==1){
                            if(!choice)continue;
                            ans=*choice;
                            if(ans.cost>old+0.035*m.width)continue;
                        }
                    }else if(ans.cost+0.005>=old)continue;
                    if constexpr(IR_PANEL==2)if(ans.cost+0.005>=old)continue;
                }else if(ans.cost+0.005>=old)continue;
                int move=0;
                for(int i=0;i<(int)regions.size();++i){
                    const int k=regions[i];
                    assert(ans.groups[i].size()==groups[k].size());
                    for(int x:ans.groups[i])move+=where[x]!=k;
                }
                if(!move)continue;
                ++d.committed;guide_accepted+=guided;d.via_small+=ans.exact;d.via_order+=!ans.exact;d.moved+=move;d.gain+=old-ans.cost;
                if constexpr(IR_MODE!=4){
                    for(int i=0;i<(int)regions.size();++i){
                        const int k=regions[i];
                        groups[k]=std::move(ans.groups[i]);
                        tree[k]=mst(groups[k]);
                        for(int j=0;j<(int)groups[k].size();++j)where[groups[k][j]]=k,index[groups[k][j]]=j;
                    }
                }
            }
#ifdef IR_AUDIT
            if constexpr(IR_GUIDE>0)std::cerr<<"IRGUIDE "<<guide_try<<' '<<guide_accepted<<'\\n';
#endif
        }
#ifdef IR_AUDIT
        double after=0;for(const auto& t:tree)after+=t.total;
        if(panel)std::cerr<<"IRPANEL "<<panel_compared<<' '<<panel_changed<<' '<<panel_rejected<<' '
          <<panel_candidates<<' '<<panel->trees<<' '<<panel->edges<<'\\n';
        std::cerr<<"IRGROUP "<<warm_tried<<' '<<warm_accepted<<' '<<tried<<' '<<accepted<<' '
           <<d.attempts<<' '<<d.small<<' '<<d.ordered<<' '<<d.committed<<' '<<d.via_small<<' '<<d.via_order<<' '
           <<d.moved<<' '<<d.states<<' '<<d.mst_calls<<' '<<d.mst_work<<' '<<d.max_union<<' '
           <<before<<' '<<after<<' '<<d.gain<<' '
           <<std::chrono::duration_cast<std::chrono::microseconds>(C::now()-group_started).count()<<'\\n';
#endif
        return {tried,accepted};''')
one('    std::vector<Edges> known(model.m);','''    if constexpr(IR_STOP_AT_GROUP){
        for(auto& a:group){
            for(int v:a)std::cout<<v<<' ';
            std::cout<<'\\n';
        }
        return 0;
    }
    std::vector<Edges> known(model.m);''')
(p/'arms.cpp').write_text(s)
