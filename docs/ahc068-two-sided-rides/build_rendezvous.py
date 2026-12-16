from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2,3),default=1);a=p.parse_args()
s=f'#define AHC068_MEET {a.style}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''        two_switches=0,two_right=0,two_shorter=0,two_trials=0,two_ties=0;''',
'''        two_switches=0,two_right=0,two_shorter=0,two_trials=0,two_ties=0,
        meet_count=0,meet_saved_lb=0,meet_visited=0;''')
put('''      int count=1;
      auto unseen_rows''','''      int count=1,middle=-1,match_cost=INT_MAX,match_balance=INT_MAX;
      auto match=[&](int u){
          if(!both)return;
          int v=at[u];
          if(parent[u]<0||parent[v]<0)return;
          const int val=layer[u]+layer[v];
          // Favor a one-sided delivery when its operation count ties. The
          // alternate style splits load amongst nearby routes.
          const int balance=AHC068_MEET==2?max(layer[u],layer[v]):min(layer[u],layer[v]);
          if(val<match_cost||(val==match_cost&&balance<match_balance)){
              match_cost=val;match_balance=balance;middle=u;
          }
      };
      auto unseen_rows''')
put('''      for(int head=0;head<count&&parent[source]<0&&(!both||parent[dual_source]<0);++head){''',
'''      for(int head=0;head<count&&(both?layer[queue[head]]<match_cost:parent[source]<0);++head){''')
put('''           parent[u]=p;layer[u]=layer[p]+1;queue[count++]=u;
           if constexpr(AHC068_MASK_FRONTIER){''',
'''           parent[u]=p;layer[u]=layer[p]+1;queue[count++]=u;
           match(u);match(pos[u]);
           if constexpr(AHC068_MASK_FRONTIER){''')
i=s.index('      assert(parent[source]>=0||(both&&parent[dual_source]>=0));')
j=s.index('      int move_number=0,',i)
s=s[:i]+'''      if(both){
          assert(middle>=0&&match_cost>=1);
          ++two_trials;meet_visited+=count;
          const int known_one=min(parent[source]<0?match_cost+1:layer[source],
                                  parent[dual_source]<0?match_cost+1:layer[dual_source]);
          meet_saved_lb+=max(0,known_one-match_cost);
      }else{
          assert(parent[source]>=0);
          middle=source;
      }
      int traveler=at[middle];
      const int other=traveler;
      const bool split=other!=target&&middle!=target;
      meet_count+=split;
      auto flip_side=[&]{
          swap(at,pos);backward=!backward;++two_switches;
      };
'''+s[j:]
i=s.index('      if(even_choice){');j=s.index('      assert(at[target]==target);',i)
leg=s[i:j];l=leg.index('      for(int p0=source;');leg=leg[l:]
leg=leg.replace('      for(int p0=source;', '      for(int p0=begin;')
leg=leg.replace('if(v!=target){','if(v!=traveler){')
leg=leg.replace('assert(pos[target]==q_final);','assert(pos[traveler]==q_final);')
s=s[:i]+'''      const auto leg=[&](int begin){
        move_number=0;
'''+leg+'''      };
      if(both&&((AHC068_MEET==3&&split&&layer[other]>layer[middle])||middle==target)){
          // Same matching edge in the inverse residual, other endpoint first.
          flip_side();
          traveler=middle;
          leg(other);
          if(middle!=target){
             flip_side();
             traveler=target;
             const int begin=pos[target];
             assert(begin==middle);
             leg(begin);
          }
      }else{
          leg(middle);
          if(other!=target){
             flip_side();
             traveler=target;
             const int begin=pos[target];
             assert(begin==other);
             leg(begin);
          }
      }
'''+s[j:]
put('''                  if(card==target)return 0;''','''                  if(card==traveler)return 0;''')
put('''<<" side_short="<<p.two_shorter<<" side_ties="<<p.two_ties<<" side_right="<<p.two_right''','''<<" side_short="<<p.two_shorter<<" side_ties="<<p.two_ties<<" side_right="<<p.two_right
      <<" meet="<<p.meet_count<<" meet_saved_lb="<<p.meet_saved_lb<<" meet_nodes="<<p.meet_visited''')
a.output.write_text(s)
