#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
cpp=(root/"incumbent.cpp").read_text()
extra=(root/"route_editor.hpp").read_text().replace("#pragma once\n","")
def change(a,b):
    global cpp
    assert cpp.count(a)==1,(a,cpp.count(a))
    cpp=cpp.replace(a,b)
change("int main() {",extra+"""
#ifndef AHC052_EDIT_ARM
#define AHC052_EDIT_ARM 2
#endif
#ifndef AHC052_EDIT_LIBRARY_ONLY
int main() {""")
change("    for(const auto& button:best.keys) {",r'''
    const auto legacy=best.route.size();
    auto route_fingerprint=[](const Solution& s) {
        uint64_t h=0xcbf29ce484222325ULL;
        auto add=[&](int v){ h=(h^uint64_t(v+1))*0x100000001b3ULL; };
        for(const auto& row:s.keys)for(int u:row)add(u);
        for(int u:s.route)add(u);
        return h;
    };
    std::vector<Solution> pool{best};
    int warm_passes=0;
    auto retain=[&](Solution candidate) {
        if(candidate.route.empty())return;
        if(candidate.route.size()<best.route.size())best=candidate;
        for(const auto& s:pool)if(s.keys==candidate.keys)return;
        pool.push_back(std::move(candidate));
        std::stable_sort(pool.begin(),pool.end(),[](const Solution& x,const Solution& y){
            return x.route.size()<y.route.size();
        });
        if(pool.size()>3)pool.resize(3);
    };
    for(int mode=4;mode<24&&Clock::now()<deadline;++mode) {
        auto candidate=model.optimize(mode,true,deadline);
        if(candidate.route.empty())break;
        ++warm_passes;
        retain(std::move(candidate));
    }
    const auto warm=best.route.size();
    const auto signature=route_fingerprint(best);
    trace_edit::Meter met;
    int restarts=0;
    if(AHC052_EDIT_ARM==1) {
        // Same common incumbent; the control can use ALL remaining time
        // for new independent keyboard trials.
        for(int mode=24;mode<2048&&Clock::now()<deadline;++mode) {
            auto candidate=model.optimize(mode,true,deadline);
            if(candidate.route.empty())break;
            ++restarts;retain(std::move(candidate));
        }
    } else if(AHC052_EDIT_ARM==2) {
        // Anneal three strong controller-route pairs and once more from the
        // best completed edited word. Controllers never change inside a run.
        for(int round=0;round<4;++round) {
            const auto now=Clock::now();
            if(now>=deadline)break;
            const auto stop=now+(deadline-now)/(4-round);
            const Solution& base=(round>=3||round>=int(pool.size()))?best:pool[round];
            auto candidate=trace_edit::polish(model,base,stop,0x37602a3813ab588eULL+round*1000759ULL,met);
            if(candidate.route.size()<best.route.size())best=std::move(candidate);
        }
    } else if(AHC052_EDIT_ARM==3) {
        auto candidate=trace_edit::polish(model,best,deadline,7231,met,true);
        if(candidate.route.size()<best.route.size())best=std::move(candidate);
    }
#ifdef AHC052_EDIT_DIAG
    std::cerr<<"Trace "<<legacy<<" "<<warm<<" "<<signature<<" "<<warm_passes<<" "<<restarts
             <<" "<<met.candidates<<" "<<met.shortsteps<<" "<<met.fullsuffix<<" "<<met.dirty
             <<" "<<met.accepted<<" "<<met.deletes<<" "<<met.repaired<<" "<<met.repairs_offered
             <<" "<<met.complete_improved<<" "<<met.max_missing<<"\n";
#endif
    for(const auto& button:best.keys) {''')
cpp+="\n#endif\n"
Path(sys.argv[1]).write_text(cpp)
