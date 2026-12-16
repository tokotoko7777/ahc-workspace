from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--margin',type=int,choices=(1,2,3),default=2)
p.add_argument('--fast',type=int,choices=(0,1),default=1)
a=p.parse_args();s=a.source.read_text()
s=f'#define AHC068_SELECTIVE_MARGIN {a.margin}\n#define AHC068_SELECTIVE_EASY {a.fast}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''      for(int head=0;head<count&&(both?layer[queue[head]]<match_cost:parent[source]<0);++head){''','''      auto one_side=[&]{
          return min(parent[source]<0?V:layer[source],parent[dual_source]<0?V:layer[dual_source]);
      };
      for(int head=0;head<count&&(both?( (!AHC068_SELECTIVE_EASY||one_side()>2)&&
             (match_cost==INT_MAX||layer[queue[head]]<match_cost+AHC068_SELECTIVE_MARGIN-1) ):parent[source]<0);++head){''')
put('''      if(both){
          assert(middle>=0&&match_cost>=1);
          ++two_trials;meet_visited+=count;
          const int known_one=min(parent[source]<0?match_cost+1:layer[source],
                                  parent[dual_source]<0?match_cost+1:layer[dual_source]);
          meet_saved_lb+=max(0,known_one-match_cost);
      }else{''','''      if(both){
          const int known_one=one_side();
          if((AHC068_SELECTIVE_EASY&&known_one<=2)||known_one<match_cost+AHC068_SELECTIVE_MARGIN){
              middle=parent[source]>=0&&layer[source]<=known_one?source:target;
              match_cost=known_one;
          }
          assert(middle>=0&&match_cost>=1);
          ++two_trials;meet_visited+=count;
          meet_saved_lb+=max(0,min(known_one,match_cost+AHC068_SELECTIVE_MARGIN)-match_cost);
      }else{''')
a.output.write_text(s)
