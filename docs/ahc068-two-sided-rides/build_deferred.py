from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2,3),default=1)
a=p.parse_args();s=a.source.read_text()
s=f'#define AHC068_DEFER {a.style}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0;''','''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0,soft_credit=0,soft_released=0,soft_displaced=0,soft_choices=0;''')
put('''      else if(adaptive){
        int key=-1;target=-1;
        for(int p:order)if(active[p]&&!children[p]){''',
'''      else if(adaptive){
        int key=-1;target=-1;
        int ready=0,wrong=0;
        for(int p:order)if(active[p]&&!children[p]){ if(pos[p]==p)++ready;else ++wrong; }
        const bool pause=wrong>0&&ready>0&&ready<(AHC068_DEFER==1?10:AHC068_DEFER==2?16:6);
        soft_choices+=pause;
        for(int p:order)if(active[p]&&!children[p]){''')
put('''           int q=pos[p],value=(q==p?4096:80-3*int(gd[p][q]));
           if(q!=p){''','''           int q=pos[p];
           if(pause&&q==p)continue;  // known correct leaves remain usable as carriers
           int value=(q==p?4096:80-3*int(gd[p][q]));
           value+=3*gd[home][p];
           if(q!=p){''')
put('''        const int p=tree_parent[target];if(p>=0)--children[p];''','''        const int p=tree_parent[target];if(p>=0)--children[p];
        if(pos[target]==target)++soft_released;''')
put('''          if(first_help){''','''          if(adaptive&&AHC068_DEFER!=1){
             const int change=(a==v&&!children[a])+(b==u&&!children[b])-(a==u&&!children[a])-(b==v&&!children[b]);
             z+=change*(AHC068_DEFER==2?3:7);
          }
          if(first_help){''')
put('''          if constexpr(AHC068_TIMING_DIAG){previous_cards[at[a]]=stamp;previous_cards[at[b]]=stamp;}''','''          if constexpr(AHC068_TIMING_DIAG){previous_cards[at[a]]=stamp;previous_cards[at[b]]=stamp;}
          if(adaptive){
            soft_displaced+=(at[a]==a&&!children[a])+(at[b]==b&&!children[b]);
            soft_credit+=(at[a]==b&&!children[b])+(at[b]==a&&!children[a]);
          }''')
put('''    if(round==0&&!adapt)p.make_order(210,12,false);
    else p.make_order(round==0?210:r.next()%V,r.next(),adapt);''','''    const bool deferred=(AHC068_DEFER==3?round%3==1:round%2==1);
    if(round==0&&!adapt)p.make_order(210,12,deferred);
    else p.make_order(round==0?210:r.next()%V,r.next(),adapt||deferred);''')
put('''<<" wide="<<p.widened<<" peels="<<p.peel_wrap''','''<<" wide="<<p.widened<<" peels="<<p.peel_wrap<<" soft_delay="<<p.soft_choices
      <<" soft_gain="<<p.soft_credit<<" soft_lost="<<p.soft_displaced<<" soft_release="<<p.soft_released''')
a.output.write_text(s)
