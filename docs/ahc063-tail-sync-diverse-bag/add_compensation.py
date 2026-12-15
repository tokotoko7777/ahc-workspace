from pathlib import Path
here=Path(__file__).resolve().parent
s=(here/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('''        void replay_window(FState s,int id,const Plan& p,int t1,int drop,int add) {
            std::string suffix;''','''        void replay_window(FState s,int id,const Plan& p,int t1,int drop,int add,std::string suffix={}) {''')
edit('''        struct Replacement {int a,b,drop,add;double score;};''','''        struct Replacement {int a,b,drop,add,donor;double score;};
        // Explore access to a chosen empty join cell with time-dependent tail
        // release. Check the actual state through the reconstructed path.
        std::vector<Route> blank_bridge(const FState& start,int anchor,int forbid,Clock::time_point cap){
            const auto release=release_time(start);
            struct Node {int16_t prev;uint8_t cell,depth,dir;};
            constexpr int top=11;
            std::array<Node,(top+1)*1024> nodes;
            std::array<bool,(top+1)*1024> seen{};
            int size=1,shortest=top+1;
            nodes[0]={-1,uint8_t(start.head()),0,0};
            std::vector<Route> ans;
            for(int i=0;i<size&&ans.size()<2;++i){
                const auto a=nodes[i];
                const int step=a.depth+1;
                if(step>top||step>shortest+2)break;
                if(!(i&63)&&Clock::now()>=cap)break;
                for(int d=0;d<4;++d){
                    const int x=z.adj[a.cell][d],key=step*1024+x*4+d;
                    if(x<0||start.food[x]||release[x]>step||
                        (i==0?x==start.at(1):d==(a.dir^1))||seen[key])continue;
                    seen[key]=true;
                    if(x!=anchor){nodes[size++]={int16_t(i),uint8_t(x),uint8_t(step),uint8_t(d)};continue;}
                    if(a.cell==forbid)continue;
                    auto state=start;
                    std::string op(1,char(d));
                    for(int j=i;j>0;j=nodes[j].prev)op.push_back(nodes[j].dir);
                    std::reverse(op.begin(),op.end());
                    bool ok=true;
                    for(int a:op)if(!apply(state,a)||state.k!=start.k){ok=false;break;}
                    if(ok){
                        shortest=std::min(shortest,step);
                        ans.push_back({state,std::move(op),double(step)});
                        if(ans.size()==2)break;
                    }
                }
            }
            return ans;
        }
        void compensate(FState s,int id,const Plan& p,int t1,int drop,int add,int donor,int rot,Clock::time_point end){
            std::string pref;
            if(t1<p.no_cut||donor<t1||donor>=int(p.path.size()))return;
            record(s,id,pref);
            for(int i=t1;i<donor;++i){
                if(!apply(s,p.path[i])||s.k!=p.before[i+1].k)return;
                pref+=p.path[i];
                record(s,id,pref);
            }
            if(s.head()!=p.before[donor].head||
               !s.food[drop]||s.food[add]||s.k!=p.before[donor].k||Clock::now()>=end)return;
            std::array<uint8_t,256> bag{};
            bag[drop]=1;
            std::vector<Route> eat;
            same_inventory_targets(s,bag,1,drop,rot,eat,end);
            const int after=donor+1;
            const int endcell=after==int(p.path.size())?-1:z.adj[add][p.path[after]];
            int trials=0;
            for(const auto& r:eat){
                if(Clock::now()>=end||trials++>=4)break;
                for(const auto& b:blank_bridge(r.s,add,endcell,end)){
                    // All moves so far check a no-bite path; this also keeps the
                    // promised replacement until both differences are cancelled.
                    replay_window(b.s,id,p,after,-1,-1,pref+r.op+b.op);
                }
            }
        }''')
edit('''                    Replacement best{a,b,-1,-1,-1e20};''','''                    Replacement best{a,b,-1,-1,-1,-1e20};''')
edit('''                            if(!good||occupied[add]||have[good]>=want[good]||suffix_visits(p,time+1,add))continue;
                            const int dist=taxi(add,drop);
                            if(dist>6)continue;''','''                            if(!good||occupied[add]||have[good]>=want[good])continue;
                            int donor=-1,pay=0;
                            if(suffix_visits(p,time+1,add)){
                                if(OPEN_BAG<3)continue;
                                const auto next=std::lower_bound(p.by_cell[add].begin(),p.by_cell[add].end(),time+2);
                                donor=(next==p.by_cell[add].end()?int(p.path.size()):*next)-1;
                                if(donor<=time+2||donor>=int(p.path.size())||donor-time>72)continue;
                                const int nextlen=donor+1==int(p.path.size())?p.final.k:p.before[donor+1].k;
                                const int oldlen=p.before[donor].k;
                                if(nextlen<=oldlen)continue;
                                pay=int(bad!=z.goal[oldlen])-int(good!=z.goal[oldlen]);
                                if(pay>0)continue;
                            }
                            const int dist=taxi(add,drop);
                            if(dist>6)continue;''')
edit('''                                + .021*a;
                            if(merit>best.score)best={a,b,drop,add,merit};''','''                                + .021*a - (donor>=0?2.2+.023*(donor-time)+2.5*pay:0);
                            if(merit>best.score)best={a,b,drop,add,donor,merit};''')
edit('''        bool window_reorder(const Plan& p,int a,int b,RNG& rng,Clock::time_point end,int width,int drop=-1,int add=-1) {''','''        bool window_reorder(const Plan& p,int a,int b,RNG& rng,Clock::time_point end,int width,int drop=-1,int add=-1,int donor=-1) {''')
edit('''                   suffix_visits(p,t1,drop)||suffix_visits(p,t1,add))return false;''','''                   suffix_visits(p,t1,drop)||(donor<0&&suffix_visits(p,t1,add)))return false;''')
edit('''            ++rollbacks;
            const int rot=rng.next()&3;''','''            ++rollbacks;
            int reties=0;
            const int rot=rng.next()&3;''')
edit('''                            replay_window(r.s,id,p,t1,drop,add);
                            replay_kept+=incumbent<curr;''','''                            if(donor<0)replay_window(r.s,id,p,t1,drop,add);
                            else if(reties++<13)compensate(r.s,id,p,t1,drop,add,donor,rot,end);
                            replay_kept+=incumbent<curr;''')
edit('''                for(auto t:replacements(p,sub)){''','''                RNG open_rng{rng.x^742389911u};
                for(auto t:replacements(p,sub)){''')
edit('''                    const bool gain=window_reorder(p,t.a,t.b,rng,lim,20,OPEN_BAG==1?t.drop:-1,OPEN_BAG==1?t.add:-1);''','''                    const bool active=OPEN_BAG!=2;
                    const bool gain=window_reorder(p,t.a,t.b,open_rng,lim,20,active?t.drop:-1,active?t.add:-1,active?t.donor:-1);''')
# When collecting the late donor, early replay is full. Only the post-donor
# continuation may be indexed. All modifiers default to no exception there.
(here/'candidate.cpp').write_text(s)
