from pathlib import Path
here=Path(__file__).resolve().parent
s=(here/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef DIVERSE_BAG
#define DIVERSE_BAG 0
#endif''','''#ifndef DIVERSE_BAG
#define DIVERSE_BAG 0
#endif
#ifndef SHORTCUT
#define SHORTCUT 0
#endif''')
start=s.index('        void beam(')
s=s[:start]+'''        bool shorten_exact(RNG& rng,Clock::time_point end){
            // Zero error / zero deficit is easy to certify cheaply before
            // allocating the neighbourhood; do not rob the hard cases.
            if(incumbent>=10000)return false;
            auto p=timeline(best,THIN_SYNC);
            if(p.final.k!=z.m||p.final.e)return false;
            struct Try {int a,b;int score;};
            std::vector<Try> jobs;
            for(int a=6;a<p.final.k;++a){
                auto s=p.meal[a-1].s;
                if(s.time>=int(p.path.size())||!apply(s,p.path[s.time])||s.k!=a||s.time<p.no_cut)continue;
                for(int b=a;b<std::min(int(p.final.k),a+6);++b){
                    const auto& t=p.meal[b].s;
                    if(t.time<s.time||t.time>=int(p.path.size()))continue;
                    const int anchor=z.adj[t.head()][p.path[t.time]];
                    const int gap=t.time+1-int(s.time),slack=gap-taxi(s.head(),anchor);
                    if(slack<2)continue;
                    if(b!=a){
                        if(b<a+2)continue;
                        int reused=0,mask=0;
                        for(int j=a;j<b;++j){
                            const int color=p.final.col[j];
                            reused+=(mask>>color)&1;
                            mask|=1<<color;
                        }
                        if(reused==0)continue;
                    }
                    jobs.push_back({a,b,slack*3-(b-a)*5});
                }
            }
            std::sort(jobs.begin(),jobs.end(),[](const Try& x,const Try& y){
                 return std::tuple(-x.score,x.a,x.b)<std::tuple(-y.score,y.a,y.b);
            });
            int kept=0,work=0;
            for(auto [a,b,v]:jobs){
                if(Clock::now()>=end||work++>=30)break;
                const auto limit=std::min(end,Clock::now()+std::chrono::milliseconds(3));
                auto s=p.meal[a-1].s;
                if(!apply(s,p.path[s.time]))continue;
                const int t1=int(p.meal[b].s.time)+1;
                if(a!=b){
                    const auto oldstart=p.meal[a].s;
                    p.meal[a].s=s;
                    // Recover the true meal location via the earlier snapshot.
                    std::array<uint8_t,256> bag{};
                    int anchor=-1;
                    for(int j=a;j<=b;++j) {
                        const auto& old=j==a?oldstart:p.meal[j].s;
                        const int x=z.adj[old.head()][p.path[old.time]];
                        if(x<0||bag[x]++||!s.food[x]){anchor=-1;break;}
                        anchor=x;
                    }
                    if(anchor>=0)kept+=window_reorder(p,a,b,rng,limit,13,-1,-1,-1,&bag,anchor);
                    p.meal[a].s=oldstart;
                }else{
                    const auto& old=p.meal[a].s;
                    const int anchor=z.adj[old.head()][p.path[old.time]];
                    if(anchor<0||!s.food[anchor])continue;
                    std::array<uint8_t,256> bag{};
                    bag[anchor]=1;
                    std::vector<Route> out;
                    same_inventory_targets(s,bag,1,anchor,rng.next()&3,out,limit);
                    ledger.clear();ledger.push_back({-1,p.path.substr(0,s.time)});
                    const int before=incumbent;
                    for(auto& r:out)if(r.s.time<t1){
                        ledger.push_back({0,std::move(r.op)});
                        replay_window(r.s,int(ledger.size())-1,p,t1,-1,-1);
                    }
                    kept+=incumbent<before;
                }
            }
            return kept>0;
        }
''' + s[start:]
edit('''        bool window_reorder(const Plan& p,int a,int b,RNG& rng,Clock::time_point end,int width,int drop=-1,int add=-1,int donor=-1) {''','''        bool window_reorder(const Plan& p,int a,int b,RNG& rng,Clock::time_point end,int width,int drop=-1,int add=-1,int donor=-1,
                            const std::array<uint8_t,256>* preset=nullptr,int preset_anchor=-1) {''')
edit('''            std::array<uint8_t,256> bag{};
            int anchor=-1;
            for(int k=a;k<=b;++k){''','''            std::array<uint8_t,256> bag{};
            int anchor=-1;
            if(preset){bag=*preset;anchor=preset_anchor;}
            else for(int k=a;k<=b;++k){''')
edit('''        for(int j=0;j<800&&Clock::now()<deadline;++j) {
            auto starts=engine.pivots(engine.best,true);
            if(arm!=11 && j%4 && !starts.empty()){
                int id=int(starts.size())-1-j%starts.size();
                engine.beam(j%3==2?width/2+1:width,5,9,deadline,random,&starts[id]);
            } else engine.beam(j%3==2?width/2+1:width,5,9,deadline,random);
        }
#ifdef STUDY''','''        for(int j=0;j<800&&Clock::now()<deadline;++j) {
            auto cap=deadline;
            if(SHORTCUT&&engine.incumbent<10000)cap-=std::chrono::milliseconds(29);
            if(Clock::now()>=cap)break;
            auto starts=engine.pivots(engine.best,true);
            if(arm!=11 && j%4 && !starts.empty()){
                int id=int(starts.size())-1-j%starts.size();
                engine.beam(j%3==2?width/2+1:width,5,9,cap,random,&starts[id]);
            } else engine.beam(j%3==2?width/2+1:width,5,9,cap,random);
        }
        if(SHORTCUT&&engine.incumbent<10000&&Clock::now()<deadline)
            engine.shorten_exact(random,deadline);
#ifdef STUDY''')
(here/'candidate.cpp').write_text(s)
