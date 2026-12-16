#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-frontier-pool.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('struct Outcome{I64 cost;int roots=0;};', '''struct Outcome{
    I64 cost;int roots=0;
    std::array<unsigned char,32> assigned{};
};''')
put('''I64 stop_cost,Score&& score,int variant,const int* prefer=nullptr)''','''I64 stop_cost,Score&& score,int variant,const int* prefer=nullptr,TP deadline=TP{})''')
put('''    for(;;){
        ++c.loops;''','''    for(;;){
        if(deadline!=TP{}&&!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=deadline)break;
        ++c.loops;''')
put('''        if(d<0){answer.cost=lower.cost;break;}''','''        if(d<0){answer.cost=lower.cost;answer.assigned=lower.assigned;break;}''')
put('struct Live {\n    std::vector<::Patch> saved;', (p/'live_frontier.inc').read_text()+'''
struct Live {
    std::vector<::Patch> saved,broad_saved;''')
put('''),paths(n) {}
    bool attempt''','''),broad_saved(AHC017_FRONTIER_LIVE?4*n:0),paths(n) {}
    bool attempt''')
put('''        Plan plan;
        {
            WindowTransaction tx(w,x);''','''        Plan plan;
        broadlive17::Move broad;
        {
            WindowTransaction tx(w,x);''')
put('''            compare_receivers(wide,-plan.value);
            if(plan.value>=0){++profile.no_safe;return false;}
            I64 sum=0;
            for(int j=0;j<w.q;++j)if(plan.group[j]!=unsigned(w.old[j])){
                auto z=local.value(j,plan.group[j],saved.data()+j*sites.count);
                if(!z){++profile.expired;return false;}
                assert(*z<INF);
                sum+=*z;
            }
            assert(sum==plan.value);
        }
        if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop){++profile.expired;return false;}''','''            compare_receivers(wide,-plan.value);
            if constexpr(AHC017_FRONTIER_LIVE)if(path&&profile.trigger%AHC017_FRONTIER_LIVE_PERIOD==0&&
                (AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(12)<stop)){
                tx.restore();
                broad=broadlive17::propose(paths,r,sites,tree,sys,x,load,std::max(I64(0),-plan.value),
                    stop-std::chrono::milliseconds(5));
                if(broad.n)broadlive17::st.edge_gain+=broad.gain-std::max(I64(0),-plan.value);
            }
            if(!broad.n){
                if(plan.value>=0){++profile.no_safe;return false;}
                I64 sum=0;
                for(int j=0;j<w.q;++j)if(plan.group[j]!=unsigned(w.old[j])){
                    auto z=local.value(j,plan.group[j],saved.data()+j*sites.count);
                    if(!z){++profile.expired;return false;}
                    assert(*z<INF);
                    sum+=*z;
                }
                assert(sum==plan.value);
            }
        }
        if(broad.n)return broadlive17::commit(broad,r,sites,tree,sys,x,load,index,timestamp,broad_saved,stop,stats,cost,best);
        if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop){++profile.expired;return false;}''')
put('''    const auto& fa=share17::frontieraudit17::prof;''','''    const auto& live=share17::broadlive17::st;
    std::cerr<<"frontier_live_tries="<<live.tries<<" frontier_live_chosen="<<live.chosen
             <<" frontier_live_committed="<<live.committed<<" frontier_live_cut="<<live.cut
             <<" frontier_live_deadline="<<live.deadline<<" frontier_live_roots="<<live.roots
             <<" frontier_live_moved="<<live.moved<<" frontier_live_staged="<<live.staged
             <<" frontier_live_benefit="<<live.benefit<<" frontier_live_increment="<<live.edge_gain
             <<" frontier_live_ns="<<live.ns<<' ';
    const auto& fa=share17::frontieraudit17::prof;''')
(p/'engine-frontier-live.cpp').write_text(s)
