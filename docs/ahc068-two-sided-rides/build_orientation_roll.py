from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2),default=1);a=p.parse_args()
s=f'#define AHC068_ORIENT_ROLL {a.style}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''        two_switches=0,two_right=0,two_shorter=0,two_trials=0,two_ties=0;''','''        two_switches=0,two_right=0,two_shorter=0,two_trials=0,two_ties=0,
        orient_roll=0,orient_other=0,orient_extra=0;''')
put('''      for(int head=0;head<count&&parent[source]<0&&(!both||parent[dual_source]<0);++head){''','''      auto first_depth=[&]{
         return min(parent[source]<0?V:layer[source],parent[dual_source]<0?V:layer[dual_source]);
      };
      const bool wave=both&&((ii%3)==0||AHC068_ORIENT_ROLL==2);
      for(int head=0;head<count&&(wave?layer[queue[head]]<first_depth()+(AHC068_ORIENT_ROLL==1?0:1):
                                  parent[source]<0&&(!both||parent[dual_source]<0));++head){''')
put('''      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''','''      bool whole=false;
      if(wave&&parent[source]>=0&&parent[dual_source]>=0&&min(layer[source],layer[dual_source])>=2
          &&max(layer[source],layer[dual_source])<=10
          &&max(layer[source],layer[dual_source])<=min(layer[source],layer[dual_source])+(AHC068_ORIENT_ROLL==1?0:1)){
         ++orient_roll;
         const auto a=at,b=pos;
         auto apply=[&](const Op& op){
            int v=0;
            visit_pairs(op,[&](int a,int b){
               int x=at[a],y=at[b];
               v+=gd[a][x]+gd[b][y]-gd[a][y]-gd[b][x];swap(at[a],at[b]);pos[x]=b;pos[y]=a;
            });
            return v;
         };
         struct Draft{int gain=0;array<Op,32> op{};int count=0;};
         auto trial=[&]{
            Draft q;
            int p0=pos[target];
            while(p0!=target){
                auto step=frontier(p0,false)[0];
                assert(step.q>=0&&q.count<int(q.op.size()));
                q.op[q.count++]=step.op;q.gain+=apply(step.op);p0=step.q;
            }
            return q;
         };
         auto first=trial();
         at=b;pos=a;
         auto second=trial();
         at=a;pos=b;
         const bool other=second.gain-16*second.count>first.gain-16*first.count;
         if(other){flip_side();++two_switches;orient_extra+=second.count>first.count;++orient_other;}
         const auto& q=other?second:first;
         if(backward){right.insert(right.end(),q.op.begin(),q.op.begin()+q.count);two_right+=q.count;}
         else out.insert(out.end(),q.op.begin(),q.op.begin()+q.count);
         for(int i=0;i<q.count;++i)apply(q.op[i]);
         moves+=q.count;whole=true;
         assert(at[target]==target);
      }
      if(!whole)for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''')
put('''<<" side_short="<<p.two_shorter<<" side_ties="<<p.two_ties<<" side_right="<<p.two_right''','''<<" side_short="<<p.two_shorter<<" side_ties="<<p.two_ties<<" side_right="<<p.two_right
      <<" orient_roll="<<p.orient_roll<<" orient_other="<<p.orient_other<<" orient_extra="<<p.orient_extra''')
a.output.write_text(s)
