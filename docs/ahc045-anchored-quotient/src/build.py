#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
text=(p/'incumbent.cpp').read_text()
h=(p.parent/'library/anchored_tree_recut.hpp').read_text().removeprefix('#pragma once\n')
a=(p/'anchored.inc').read_text().replace('// REUSE_METHOD',(p/'receipt.inc').read_text()).replace(
    '} // namespace anchored045\n',(p/'mixing.inc').read_text()+'\n} // namespace anchored045\n')
n='#ifndef AHC045_UNIT\n';assert text.count(n)==1
where='    f.tree=model.used;\n';assert text.count(where)==1
x=(text.replace(n,h+'\n'+a+'\n'+n)
        .replace(where,where+'    anchored045::run(model,group,known,final_particles,done);\n'))
decl='''namespace anchored045 {
static std::vector<std::vector<int>> mix_queries(Model&,
   const std::vector<std::vector<int>>&,const std::vector<Edges>&,
   const std::vector<std::vector<std::array<int,2>>>&,certified_mst::Clock::time_point,int);
}
'''
mix='        while(m.used<final_limit&&!active.empty()){\n'
assert x.count(mix)==1
x=x.replace('struct Adaptive045 {',decl+'struct Adaptive045 {')
x=x.replace(mix,(p/'adapt_prepare.inc').read_text()+mix+(p/'adapt_mix.inc').read_text())
for i,k in enumerate(('diagnose','passive','spare','receipt','mix','mix_shadow','mix_near')):
 (p/(k+'.cpp')).write_text(x.replace('#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n#define ANCHOR_MODE '+str(i),1))
