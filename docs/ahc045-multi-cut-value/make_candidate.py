from pathlib import Path
p=Path(__file__).parent
s=(p/'incumbent.cpp').read_text().replace('#include <algorithm>','#include <algorithm>\n#include <iterator>\n#include <map>',1)
s='''#ifndef ADAPT_REFRESH
#define ADAPT_REFRESH 0
#endif
#ifndef ADAPT_SURVIVE
#define ADAPT_SURVIVE 0
#endif
#ifndef ADAPT_CACHE
#define ADAPT_CACHE 1
#endif
#ifndef ADAPT_COMPARE
#define ADAPT_COMPARE 0
#endif
#ifndef ADAPT_BUNDLE
#define ADAPT_BUNDLE 0
#endif
#ifndef ADAPT_MODE
#define ADAPT_MODE 3
#endif
#ifndef ADAPT_MS
#define ADAPT_MS 220
#endif
#ifndef ADAPT_PREFIX
#define ADAPT_PREFIX 60
#endif
#ifndef ADAPT_POOL
#define ADAPT_POOL 1
#endif
#ifndef ADAPT_RESERVE
#define ADAPT_RESERVE 440
#endif
#ifndef ADAPT_SHORTLIST
#define ADAPT_SHORTLIST 4
#endif
#ifndef ADAPT_EQUAL
#define ADAPT_EQUAL 0
#endif
'''+s
a='void latent(Model& model) {'
b='''void latent(Model& model,std::vector<std::vector<std::array<int,2>>>* panel=nullptr,
            certified_mst::Clock::time_point cap=certified_mst::Clock::time_point::max()) {'''
assert s.count(a)==1;s=s.replace(a,b)
s=s.replace('''    const int particles=LATENT_PARTICLES;
    auto reserve=std::chrono::milliseconds(120);''','''    const int particles=panel?8:LATENT_PARTICLES;
    const int step_limit=panel?56:LATENT_STEPS;
    auto reserve=std::chrono::milliseconds(panel?0:120);
    const auto deadline=std::min(model.stop,cap);''')
s=s.replace('certified_mst::Clock::now()+reserve>=model.stop','certified_mst::Clock::now()+reserve>=deadline')
s=s.replace('it<LATENT_STEPS','it<step_limit')
s=s.replace('0.71f*it/LATENT_STEPS','0.71f*it/step_limit')
a='''        if constexpr(LATENT_FULL){
            for(int key:pairs){'''
b='''        if(panel){
            std::vector<std::array<int,2>> one(n);
            for(int i=0;i<n;++i){
                auto box=model.pos[i];
                one[i]={std::clamp(int(std::lround(x[i][0]*model.width)),box.lx,box.rx),
                        std::clamp(int(std::lround(x[i][1]*model.width)),box.ly,box.ry)};
            }
            panel->push_back(std::move(one));
        }
        if constexpr(LATENT_FULL) if(!panel){
            for(int key:pairs){'''
assert a in s;s=s.replace(a,b)
s=s.replace('    if(!reps)return;', '    if(!reps||panel)return;')
a='// Remove one vertex from a known MST'
h=(p/'window_value.hpp').read_text().replace('#pragma once\n','',1)
s=s.replace(a,h+'\n'+(p/'adaptive.part').read_text().replace('    multi_cut045::Local shape(', (p/'bundle.part').read_text()+'\n    multi_cut045::Local shape(',1)+'\n'+a,1)
a='    model.fit(group,known);'
b='    if constexpr(ADAPT_MODE<0)model.fit(group,known);\n    else Adaptive045(model,group,known).run();'
assert a in s;s=s.replace(a,b)
(p/'research.cpp').write_text(s)
