from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2,3),default=1);a=p.parse_args()
s=f'#define AHC068_INVERSE {a.style}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0;};''','''struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0,inverse_runs=0,inverse_wins=0,top_is_inverse=0;};''')
put('''    vector<ScheduleTape> pool;
    int noImprove=0;
    p.novel=true;p.initial=initial;''','''    array<vector<ScheduleTape>,2> parents;
    array<int,2> stalled{},tries{};
    Board inverse{};
    for(int u=0;u<V;++u)inverse[initial[u]]=u;
    p.novel=true;''')
put('''        ScheduleTape t;
        bool fresh=pool.empty()||i%diversify==0;''','''        ScheduleTape t;
        // Forward and inverse boards never share tapes or otherwise changed
        // prefix states. Reversal is only on the complete emitted program.
        const int orientation=AHC068_INVERSE==1?(i%3==2):AHC068_INVERSE==2?(i&1):
                (i%5==2||i%5==4||(i%5==3&&parents[1].size()&&
                    (parents[0].empty()||parents[1].front().route.size()<parents[0].front().route.size())));
        p.initial=orientation?inverse:initial;
        auto& pool=parents[orientation];auto& noImprove=stalled[orientation];
        auto& attempts=tries[orientation];
        ++stats.inverse_runs*0; // removed below; increment separately
        stats.inverse_runs+=orientation;
        const int number=attempts++;
        bool fresh=pool.empty()||number%diversify==0;'''.replace('        ++stats.inverse_runs*0; // removed below; increment separately\n',''))
put('''        if(t.route.size()<best.size()){best=t.route;noImprove=0;}''','''        if(t.route.size()<best.size()){
            best=t.route;
            if(orientation)reverse(best.begin(),best.end());
            stats.top_is_inverse=orientation;stats.inverse_wins+=orientation;
            noImprove=0;
        }''')
put('''<<" suffix_audited="<<reuse_stats.retied''','''<<" inverse_runs="<<reuse_stats.inverse_runs<<" inverse_wins="<<reuse_stats.inverse_wins
      <<" inverse_top="<<reuse_stats.top_is_inverse<<" suffix_audited="<<reuse_stats.retied''')
a.output.write_text(s)
