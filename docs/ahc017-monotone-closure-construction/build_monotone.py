#!/usr/bin/env python3
"""Alternative independent exact shortest-path construction before incumbent search."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
a='#ifndef AHC017_NO_MAIN\nint main()'
assert s.count(a)==1
s=s.replace(a,(p/'monotone17.inc').read_text()+'\n'+a)
a='''    auto [start,connected]=archived_warm(r,conflict);
    std::vector<int> res=start;'''
assert s.count(a)==1
s=s.replace(a,'''    auto [start,connected]=archived_warm(r,conflict);
    if constexpr(AHC017_MONOTONE){
        if(connected){
            Graph g(r);
            const auto roots=sparse17::balanced(xy);
            const auto until=begin+std::chrono::milliseconds(AHC017_BUILD_ONLY?2500:1150);
            auto guess=monotone17::build(r,g,roots,until-std::chrono::milliseconds(80));
            start=monotone17::select(g,roots,start,guess,until);
        }
    }
    std::vector<int> res=start;''')
a='''#if AHC017_MODE != 0
    if(connected){'''
assert s.count(a)==1
s=s.replace(a,'''#if AHC017_MODE != 0 && AHC017_BUILD_ONLY == 0
    if(connected){''')
a='    std::uint64_t hash=1469598103934665603ULL;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& mc=monotone17::stat;
    std::cerr<<"greedy_edges="<<mc.placed<<" greedy_eval="<<mc.choices<<" greedy_bad="<<mc.illegal
             <<" greedy_skip="<<mc.partial<<" greedy_fallback="<<mc.fallback
             <<" greedy_compared="<<mc.compare<<" greedy_selected="<<mc.selected
             <<" greedy_old="<<mc.old_value<<" greedy_new="<<mc.new_value<<' ';
'''+a)
(p/'engine-monotone.cpp').write_text(s)
