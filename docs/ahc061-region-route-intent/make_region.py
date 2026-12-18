from pathlib import Path
src=Path('prior/ahc061-rival-gate-20261217/ahc061-multiplayer-reselection/candidate.cpp').read_text()
src=src.replace('#define CHOICE 1','#define CHOICE 0',1)
src='''#ifndef REGION
#define REGION 1
#endif
#include <queue>
#include <tuple>
'''+src
def sub(a,b):
    global src
    assert src.count(a)==1,(a,src.count(a))
    src=src.replace(a,b)
sub('    int mode=0,budget_ms=LIMIT_MS,shortlist=8,paths=44,depth_cap=10;',
    Path('region.inc').read_text()+'    int mode=0,budget_ms=LIMIT_MS,shortlist=8,paths=44,depth_cap=10;')
sub('        int limit=std::min<int>(shortlist,ranks.size());',
    '        int limit=std::min<int>(shortlist+(route.trial>=shortlist),ranks.size());')
sub('                double integral=0;\n                auto belief=after_first;',
    '                double integral=0;\n                bool underway=route.trial>=0&&j==route.trial;\n                auto belief=after_first;')
sub('                        actions[0]=own(b,foe,t+d,mode>=6?2:mode>=3);',
    '''                        const int proposed=underway&&d<=route.steps+1?advance_region(b,foe):-1;
                        if(proposed<0)underway=false;
                        else ++route_steps;
                        actions[0]=proposed>=0?proposed:own(b,foe,t+d,mode>=6?2:mode>=3);''')
sub('        if(best!=0)++own_changes;',
    '''        if(best!=0)++own_changes;
        if(best==route.trial)++route_choices;''')
sub('        if(mode>0)return ledger(ranked,probs,turn,deadline);',
    '''        if(mode>0){
            route=RegionPlan{};
            if constexpr(REGION){
                route=make_region_plan(root_for_value,ranked,turn);
                if(route.goal>=0){
                    ++route_turns;
                    if constexpr(REGION!=2){
                        const int i=std::min<int>(shortlist,ranked.size());
                        const auto it=std::find_if(ranked.begin(),ranked.end(),[&](auto x){return x.second==route.first;});
                        assert(it!=ranked.end());
                        const auto alt=*it;
                        ranked.insert(ranked.begin()+i,alt);
                        route.trial=i;
                        ++route_roots;
                    }
                }
            }
            return ledger(ranked,probs,turn,deadline);
        }''')
sub('    if(trace)std::cerr<<"Reselect "',
    '''    if(trace)std::cerr<<"Bridge "<<p.route_turns<<' '<<p.route_roots<<' '<<p.route_choices<<' '<<p.route_steps<<'\\n';
    if(trace)std::cerr<<"Reselect "''')
Path('region.cpp').write_text(src)
