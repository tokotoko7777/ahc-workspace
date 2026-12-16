from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--hot',type=int,choices=(0,1,2),default=1);p.add_argument('--prune',type=int,choices=(0,1),default=1)
a=p.parse_args();s=a.source.read_text()
s=f'#define AHC068_HOT {a.hot}\n#define AHC068_LEN_PRUNE {a.prune}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''  bool adaptive=false,novel=false;''','''  bool adaptive=false,novel=false;''')
put('''      const vector<Op>* old_route=nullptr,const vector<int>* old_cuts=nullptr,vector<int>* cuts=nullptr)const{''','''      const vector<Op>* old_route=nullptr,const vector<int>* old_cuts=nullptr,vector<int>* cuts=nullptr,
      int length_limit=INT_MAX,bool* impossible_length=nullptr)const{''')
put('''        assert(q_final>=0);out.push_back(op);++moves;
        assert(!wide''','''        assert(q_final>=0);out.push_back(op);++moves;
        if(AHC068_LEN_PRUNE&&int(out.size())>length_limit){
            assert(impossible_length);*impossible_length=true;
            return {};
        }
        assert(!wide''')
put('''struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0;};''','''struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0,pruned=0;};''')
put('''          const int a=rng.next()%(V-1);
          const int span=1+int(rng.next()%((steps>1)?20:9));''','''          int a=rng.next()%(V-1);
          if(AHC068_HOT&&o.cut.size()==V+1&&rep%3!=2){
              auto weight=[&](int i){
                  const int steps=o.cut[i+1]-o.cut[i];
                  if(AHC068_HOT==1)return 10*steps+i/80;
                  int before=max(0,i-2),after=min(V,i+3);
                  return 6*steps+(o.cut[after]-o.cut[before])*2+i/80;
              };
              for(int q=0;q<(AHC068_HOT==2?3:2);++q){
                  int other=rng.next()%(V-1);
                  if(weight(other)>weight(a))a=other;
              }
          }
          const int span=1+int(rng.next()%((steps>1)?20:9));''')
put('''            t.order=pool[pick].order;t.parent=pool[pick].parent;t.root=pool[pick].root;''',
'''            t.order=pool[pick].order;t.parent=pool[pick].parent;t.root=pool[pick].root;
            if(AHC068_HOT)t.cut=pool[pick].cut;''')
put('''        t.route=p.solve(true,stop,3,from,seed?&seed->route:nullptr,seed?&seed->cut:nullptr,&t.cut);
        if(t.route.empty())continue;''',
'''        const int bound=!fresh&&pick>=0?int(pool[pick].route.size()):pool.size()==3?int(pool.back().route.size()):INT_MAX;
        bool pruned=false;
        t.route=p.solve(true,stop,3,from,seed?&seed->route:nullptr,seed?&seed->cut:nullptr,&t.cut,bound,&pruned);
        // Preserve every state the complete evaluation could accept. On a
        // rejected overlong route, preserve attempt and stagnation counters
        // so fixed-work output and random trajectories remain comparable.
        if(pruned){++stats.pruned;++stats.generations;++noImprove;continue;}
        if(t.route.empty())continue;''')
put('''<<" suffix_audited="<<reuse_stats.retied''','''<<" suffix_pruned="<<reuse_stats.pruned<<" suffix_audited="<<reuse_stats.retied''')
a.output.write_text(s)
