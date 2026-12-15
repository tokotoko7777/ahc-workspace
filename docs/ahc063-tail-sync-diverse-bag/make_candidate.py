from pathlib import Path
here=Path(__file__).resolve().parent
s=(here/'incumbent.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('#include <cstdlib>', '#include <cstdlib>\n#include <climits>')
edit('    struct FState {','''#ifndef THIN_SYNC
#define THIN_SYNC 1
#endif
#ifndef OPEN_BAG
#define OPEN_BAG 1
#endif
// OPEN_BAG=2 is a separate, equal-slot extra closed-window control.
    struct FState {''')
edit('''        void record(const FState& s,int from,const std::string& tail={}){
            int r=cost(s);''','''        void record_value(int r,int time,int from,const std::string& tail){''')
edit('''            assert(best.size()==s.time);
        }
        struct Route''','''            assert(int(best.size())==time);
        }
        void record(const FState& s,int from,const std::string& tail={}){
            record_value(cost(s),s.time,from,tail);
        }
        struct Route''')
edit('''        struct Plan {
            std::string path;''','''        struct SyncStamp {
            uint64_t bh,fh;
            int best_at=-1,best_cost=0;
        };
        struct Plan {
            std::string path;
            // Before step t. Last-cut food array + last-cut-phase consumption
            // times reconstruct exact old food only when a hash hit needs it.
            std::vector<SyncStamp> stamps;
            int no_cut=0;
            std::array<int,256> eaten{};
            std::array<uint8_t,256> at_last_cut{};
            int food_at(int x,int t)const{return eaten[x]<t?0:at_last_cut[x];}''')
edit('''        Plan timeline(const std::string& solution) const {''','''        Plan timeline(const std::string& solution,bool sync=false) const {''')
edit('''            plan.meal.resize(z.m);
            for(char c:solution){''','''            plan.meal.resize(z.m);
            if(sync){
                plan.stamps.reserve(solution.size()+1);
                plan.eaten.fill(INT_MAX);
                plan.at_last_cut=s.food;
            }
            for(char c:solution){''')
edit('''                if(x>=0&&s.food[x])plan.meal[s.k]={s,{}};
                if(!apply(s,d))std::abort();
                plan.path.push_back(char(d));''','''                if(x>=0&&s.food[x])plan.meal[s.k]={s,{}};
                if(sync){
                    plan.stamps.push_back({s.bh,s.fh,t,cost(s)});
                    if(x>=0&&s.food[x])plan.eaten[x]=t;
                }
                const int older=s.k;
                if(!apply(s,d))std::abort();
                if(sync&&s.k<older){
                    plan.no_cut=t+1;
                    plan.at_last_cut=s.food;
                    plan.eaten.fill(INT_MAX);
                }
                plan.path.push_back(char(d));''')
edit('''            plan.final=s;
            return plan;''','''            plan.final=s;
            if(sync){
                int t=plan.path.size();
                plan.stamps.push_back({s.bh,s.fh,t,cost(s)});
                for(int i=t-1;i>=plan.no_cut;--i)if(plan.stamps[i+1].best_cost<plan.stamps[i].best_cost){
                    plan.stamps[i].best_cost=plan.stamps[i+1].best_cost;
                    plan.stamps[i].best_at=plan.stamps[i+1].best_at;
                }
            }
            return plan;''')
start=s.index('        bool window_reorder(')
s=s[:start]+'''        long long sync_steps=0,sync_skipped=0,sync_hits=0,sync_board=0,open_trials=0,open_joins=0,open_wins=0;
        bool suffix_visits(const Plan& p,int start,int x)const{
            return p.final.head()==x || (!p.by_cell[x].empty() && p.by_cell[x].back()>=start);
        }
        bool matching_body(const FState& s,const Plan& p,int t)const{
            for(int j=0;j<s.k;++j){
                const int u=t-j;
                const int x=u<0?(4+u)*z.n:u==int(p.path.size())?p.final.head():p.before[u].head;
                if(s.at(j)!=x)return false;
            }
            return true;
        }
        bool sync_replay(const FState& s,const Plan& p,int t,bool proven_food,int drop,int add) {
            const auto& old=p.stamps[t];
            if(s.k!=p.before[t].k||s.bh!=old.bh)return false;
            // Unvisited substitutions are semantically dead in a no-cut suffix.
            // Hashes reject; actual equality comes from induction or full checks.
            if(!proven_food){
                uint64_t a=s.fh,b=old.fh;
                if(drop>=0) {
                    a^=zz[drop][s.food[drop]]^zz[add][s.food[add]];
                    b^=zz[drop][p.food_at(drop,t)]^zz[add][p.food_at(add,t)];
                }
                if(a!=b)return false;
            }
            if(!matching_body(s,p,t))return false;
            if(!proven_food){
#ifdef WORK_PROBE
                ++sync_board;
#endif
                for(int x=0;x<z.n*z.n;++x)
                    if(x!=drop&&x!=add&&s.food[x]!=p.food_at(x,t))return false;
            }
            return true;
        }
        void replay_window(FState s,int id,const Plan& p,int t1,int drop,int add) {
            std::string suffix;
            record(s,id,suffix);
            const int total=p.path.size();
            bool proven=t1>=p.no_cut;
#if defined(FORCE_EXACT_FOOD)
            proven=false;
#endif
            for(int i=t1;i<total;++i){
                if(THIN_SYNC && i>=p.no_cut && total-i>=8 && !p.stamps.empty() &&
                  p.stamps[i].best_at-i+int(s.time)<=65535 && sync_replay(s,p,i,proven,drop,add)){
                    const auto& q=p.stamps[i];
                    const int value=q.best_cost+int(s.time)-i+10000*(int(s.e)-int(p.before[i].e));
#ifdef CHECK_SYNC
                    FState brute=s;
                    int got=cost(brute),at=i;
                    for(int j=i;j<total;++j){
                        if(!apply(brute,p.path[j]))std::abort();
                        if(cost(brute)<got){got=cost(brute);at=j+1;}
                    }
                    if(got!=value||at!=q.best_at)std::abort();
#endif
#ifdef WORK_PROBE
                    ++sync_hits;sync_skipped+=total-i;
#endif
                    if(value<incumbent){
                        suffix.append(p.path,i,q.best_at-i);
                        record_value(value,s.time+q.best_at-i,id,suffix);
                    }
                    break;
                }
                const int previous=s.k;
                if(!apply(s,p.path[i]))break;
                if(s.k<previous)proven=false;
#ifdef WORK_PROBE
                ++sync_steps;
#endif
                suffix+=p.path[i];
                record(s,id,suffix);
            }
        }
        struct Replacement {int a,b,drop,add;double score;};
        std::vector<Replacement> replacements(const Plan& p,Clock::time_point end) const{
            std::vector<Replacement> tests;
            for(int a=5;a+2<p.final.k&&Clock::now()<end;++a){
                auto const& start=p.meal[a].s;
                std::array<int,8> have{},want{};
                std::array<uint8_t,256> occupied{};
                std::array<int,8> cells{};
                int errors=0;
                for(int b=a;b<std::min(a+7,int(p.final.k));++b){
                    auto const& meal=p.meal[b].s;
                    const int time=meal.time;
                    if(time<start.time||time>=int(p.path.size()))break;
                    const int x=z.adj[meal.head()][p.path[time]];
                    if(x<0||!start.food[x]||occupied[x]++)break;
                    cells[b-a]=x;
                    const int color=start.food[x],goal=z.goal[b];
                    ++have[color];++want[goal];errors+=color!=goal;
                    if(!errors||b<a+2||time+1<p.no_cut||time-start.time>42)continue;
                    int misses=0;
                    for(int c=1;c<=z.c;++c)misses+=std::max(0,want[c]-have[c]);
                    if(!misses)continue;
                    Replacement best{a,b,-1,-1,-1e20};
                    for(int j=a;j<b;++j){
                        const int drop=cells[j-a],bad=start.food[drop];
                        if(have[bad]<=want[bad]||suffix_visits(p,time+1,drop))continue;
                        for(int add=0;add<z.n*z.n;++add){
                            const int good=start.food[add];
                            if(!good||occupied[add]||have[good]>=want[good]||suffix_visits(p,time+1,add))continue;
                            const int dist=taxi(add,drop);
                            if(dist>6)continue;
                            int between=99;
                            for(int k=a;k<=b;++k) if(k!=j) between=std::min(between,taxi(add,cells[k-a]));
                            const double merit=13+1.7*std::min(3,errors) + (z.goal[j]==good?3:0)
                                - 1.05*(b-a)-.69*dist-.67*between-.071*(time-start.time)
                                + .021*a;
                            if(merit>best.score)best={a,b,drop,add,merit};
                        }
                    }
                    if(best.add>=0)tests.push_back(best);
                }
            }
            std::sort(tests.begin(),tests.end(),[](const auto& u,const auto& v){
                return std::pair(-u.score,std::tuple(u.a,u.b,u.drop,u.add))<
                       std::pair(-v.score,std::tuple(v.a,v.b,v.drop,v.add));
            });
            return tests;
        }
''' + s[start:]
edit('''        bool window_reorder(const Plan& p,int a,int b,RNG& rng,Clock::time_point end,int width) {''','''        bool window_reorder(const Plan& p,int a,int b,RNG& rng,Clock::time_point end,int width,int drop=-1,int add=-1) {''')
edit('''            for(int i=start.time+1;i<t1;++i)if(p.before[i].k<p.before[i-1].k)return false;
            const int basecost=incumbent;''','''            for(int i=start.time+1;i<t1;++i)if(p.before[i].k<p.before[i-1].k)return false;
            // Reject any overwritten or re-eaten cell, not just repeats in plan.meal.
            if(drop>=0){
                if(drop==anchor||!bag[drop]||bag[add]||!start.food[add]||
                   suffix_visits(p,t1,drop)||suffix_visits(p,t1,add))return false;
                bag[drop]=0;bag[add]=1;
            }
            const int basecost=incumbent;''')
edit('''                            FState s=r.s;
                            assert(s.head()==anchor);
                            std::string suffix;
                            const int curr=incumbent;
                            ++replay_probes;
                            record(s,id,suffix);
                            for(int i=t1;i<int(p.path.size());++i) {
                                if(!apply(s,p.path[i]))break;
                                suffix+=p.path[i];
                                record(s,id,suffix);
                            }
                            replay_kept+=incumbent<curr;''','''                            assert(r.s.head()==anchor);
                            const int curr=incumbent;
                            ++replay_probes;
#ifdef WORK_PROBE
                            open_joins+=drop>=0;
#endif
                            replay_window(r.s,id,p,t1,drop,add);
                            replay_kept+=incumbent<curr;''')
edit('''        bool inventory_patch(RNG& rng,Clock::time_point end,bool every) {
            auto p=timeline(best);''','''        bool inventory_patch(RNG& rng,Clock::time_point end,bool every) {
            auto p=timeline(best,THIN_SYNC);''')
edit('''        bool inventory_priority(RNG& rng,Clock::time_point end) {
            auto p=timeline(best);''','''        bool inventory_priority(RNG& rng,Clock::time_point end) {
            auto p=timeline(best,THIN_SYNC);''')
edit('''            bool any=false;
            int st=0;for(auto t:tests){''','''            bool any=false;
            if(OPEN_BAG){
                const auto sub=std::min(end,Clock::now()+std::chrono::milliseconds(28));
                for(auto t:replacements(p,sub)){
                    if(Clock::now()>=sub||open_trials>=8)break;
                    ++open_trials;
                    const auto lim=std::min(sub,Clock::now()+std::chrono::milliseconds(6));
                    const bool gain=window_reorder(p,t.a,t.b,rng,lim,20,OPEN_BAG==1?t.drop:-1,OPEN_BAG==1?t.add:-1);
                    any|=gain;
                    open_wins+=gain;
                }
            }
            int st=0;for(auto t:tests){''')
edit('''                 <<engine.replay_probes<<' '<<engine.replay_kept<<' '<<engine.rollback_kept<<' '<<engine.passes<<'\\n';''','''                 <<engine.replay_probes<<' '<<engine.replay_kept<<' '<<engine.rollback_kept<<' '<<engine.passes<<'\\n';
        std::cerr<<"new_work "<<engine.sync_steps<<' '<<engine.sync_skipped<<' '<<engine.sync_hits<<' '<<engine.sync_board
                 <<' '<<engine.open_trials<<' '<<engine.open_joins<<' '<<engine.open_wins<<'\\n';''')
(here/'candidate.cpp').write_text(s)
