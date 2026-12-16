from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2),default=1)
a=p.parse_args();s=f'#define AHC068_MEET_PAIR {a.style}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''        meet_count=0,meet_saved_lb=0,meet_visited=0;''','''        meet_count=0,meet_saved_lb=0,meet_visited=0,pair_trials=0,pair_applied=0,pair_next=0;''')
put('''      int count=1,middle=-1,match_cost=INT_MAX,match_balance=INT_MAX;''',
'''      int count=1,middle=-1,match_cost=INT_MAX,match_balance=INT_MAX;
      int ties[6],num_ties=0;''')
put('''          const int val=layer[u]+layer[v];
          // Favor''','''          const int val=layer[u]+layer[v];
          if(val<match_cost)num_ties=0;
          if(val<=match_cost&&val==2&&layer[u]==1&&layer[v]==1&&num_ties<6&&
             std::find(ties,ties+num_ties,u)==ties+num_ties)ties[num_ties++]=u;
          // Favor''')
i='''      if(both&&((AHC068_MEET==3&&split&&layer[other]>layer[middle])||middle==target)){'''
x='''      struct PairPlan{Op a{},b{};int merit=INT_MIN;bool inverse=false,next=false;};
      PairPlan chosen{};
      if(both&&match_cost==2&&num_ties>0){
         const int successor=!adaptive&&ii+1<V?order[ii+1]:-1;
         const bool was_ready=successor>=0&&at[successor]==successor;
         auto exact_swap=[&](const Op& o) {
            int value=0;
            visit_pairs(o,[&](int a,int b){
                assert(active[a]&&active[b]);
                int x=at[a],y=at[b];
                value+=gd[a][x]+gd[b][y]-gd[a][y]-gd[b][x];
                swap(at[a],at[b]);pos[x]=b;pos[y]=a;
            });
            return value;
         };
         for(int j=0;j<num_ties;++j){
             const int a=ties[j],b=at[a];
             for(int orientation=0;orientation<(AHC068_MEET_PAIR==2?2:1);++orientation){
                 ++pair_trials;
                 if(orientation)swap(at,pos);
                 const auto op=frontier(orientation?b:a,false)[0].op;
                 const int base=exact_swap(op);
                 swap(at,pos);
                 const auto tail=frontier(orientation?a:b,false)[0].op;
                 const int bonus=exact_swap(tail);
                 assert(at[target]==target);
                 const bool next=successor>=0&&!was_ready&&at[successor]==successor;
                 const int merit=base+bonus+(next?24:0);
                 exact_swap(tail);swap(at,pos);exact_swap(op);
                 if(orientation)swap(at,pos);
                 // Pure plans with two moves are not replaced merely due to
                 // proxy merit. A real early arrival of the next fixed goal
                 // guarantees at least an immediately skipped placement.
                 if(merit>chosen.merit&&(split||next))chosen={op,tail,merit,orientation!=0,next};
             }
         }
         if(chosen.merit!=INT_MIN){
             ++pair_applied;pair_next+=chosen.next;
             if(chosen.inverse)flip_side();
             if(backward){right.push_back(chosen.a);++two_right;}else out.push_back(chosen.a);
             exact_swap(chosen.a);flip_side();
             if(backward){right.push_back(chosen.b);++two_right;}else out.push_back(chosen.b);
             exact_swap(chosen.b);moves+=2;
             assert(at[target]==target);
         }
      }
      if(chosen.merit!=INT_MIN){}
      else if(both&&((AHC068_MEET==3&&split&&layer[other]>layer[middle])||middle==target)){'''
put(i,x)
put('''<<" meet="<<p.meet_count<<" meet_saved_lb="<<p.meet_saved_lb<<" meet_nodes="<<p.meet_visited''',
'''<<" meet="<<p.meet_count<<" meet_saved_lb="<<p.meet_saved_lb<<" meet_nodes="<<p.meet_visited
      <<" pair_trial="<<p.pair_trials<<" pair_applied="<<p.pair_applied<<" pair_next="<<p.pair_next''')
a.output.write_text(s)
