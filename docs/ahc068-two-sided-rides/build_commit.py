from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2,3),default=1)
a=p.parse_args();s=a.source.read_text()
s=f'#define AHC068_CHAIN {a.style}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0;''','''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0,chain=0,chain_checks=0;''')
put('''      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''','''      MoveEval committed{};
      for(int p0=source;p0!=target;){
        const bool apply_pending=committed.q>=0;
        const bool check=!apply_pending&&AHC068_LOOK''')
put('''        auto first=frontier(p0,check);
        int selected=0;''','''        auto first=apply_pending?array<MoveEval,3>{committed,{},{}}:frontier(p0,check);
        if(apply_pending){committed={};++chain;}
        int selected=0;
        array<MoveEval,3> follow_up{};
        array<int,3> together{};''')
put('''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;
            if(AHC068_PROFILE>0){''','''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;
            follow_up[i]=follow;
            visit_pairs(follow.op,[&](int a,int b){
                int x=at[a],y=at[b];
                together[i]+=(x!=target&&mark[x]>0&&gd[b][x]<gd[a][x])
                            +(y!=target&&mark[y]>0&&gd[a][y]<gd[b][y]);
            });
            if(AHC068_PROFILE>0){''')
put('''          look_changed+=selected!=0;
        }''','''          look_changed+=selected!=0;
          ++chain_checks;
          if((AHC068_CHAIN==1||together[selected]>0)&&
             (AHC068_CHAIN!=3||selected>0||layer[p0]==2)){
               assert(follow_up[selected].q>=0);
               committed=follow_up[selected];
          }
        }''')
put('''<<" changed="<<p.look_changed<<" ride="<<p.onside''','''<<" changed="<<p.look_changed<<" committed="<<p.chain<<" chain_checks="<<p.chain_checks<<" ride="<<p.onside''')
a.output.write_text(s)
