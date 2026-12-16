from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--every',type=int,choices=(1,2,3),default=1)
p.add_argument('--gate',type=int,choices=(0,1,2),default=1)
p.add_argument('--variant',type=int,choices=(0,1,2,3),default=1)
a=p.parse_args();s=a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''#define AHC068_LOOK 1''',f'''#define AHC068_LOOK {a.every}
#define AHC068_ADM_GATE {a.gate}
#define AHC068_RIDER {a.variant}''')
put('''    bool adaptive=false''','''    bool adaptive=false''') if '    bool adaptive=false' in s else None
put('''      auto frontier=[&](int p0,bool top){''','''      auto frontier=[&](int p0,bool top,const int8_t* first_help=nullptr){''')
put('''          return z+arrival_bonus*((a==v)+(b==u)-(a==u)-(b==v));''','''          if(first_help){
              const int x=int(gd[a][u])-gd[b][u],y=int(gd[b][v])-gd[a][v];
              auto credit=[&](int card,int gain,int to){
                  if(card==target)return 0;
                  const int had=first_help[card];
                  if(had>0&&gain>0)return AHC068_RIDER>=2?3+min(5,min(had,gain)):3;
                  if(had>0&&gain<=-had&&AHC068_RIDER>=3)return -2;
                  if(to==card&&AHC068_RIDER==2)return 2;
                  return 0;
              };
              z+=credit(u,x,b)+credit(v,y,a);
          }
          return z+arrival_bonus*((a==v)+(b==u)-(a==u)-(b==v));''')
put('''        if(check&&first[1].q>=0&&(AHC068_PROFILE>0||first[0].merit-first[1].merit<=12)){''',
'''        // Geometry only restricts when to buy an extra expansion.
        int close=AHC068_ADM_GATE==2?7:AHC068_ADM_GATE==1?12:22;
        bool turns=first[1].q>=0&&((first[0].q/N==p0/N)!=(first[1].q/N==p0/N));
        bool wide_enough=first[0].op.h*first[0].op.w>=8||first[1].op.h*first[1].op.w>=8;
        if(check&&first[1].q>=0&&first[0].merit-first[1].merit<=close&&
            (AHC068_ADM_GATE!=2||turns||wide_enough)){''')
put('''            visit_pairs(step.op,[&](int a,int b){swap(at[a],at[b]);});
            const auto follow=frontier(step.q,false)[0];''','''            array<int8_t,V> mark{};
            visit_pairs(step.op,[&](int a,int b){
               if constexpr(AHC068_RIDER){
                   int u=at[a],v=at[b];
                   mark[u]=clamp(int(gd[a][u])-gd[b][u],-100,100);
                   mark[v]=clamp(int(gd[b][v])-gd[a][v],-100,100);
               }
               swap(at[a],at[b]);
            });
            const auto follow=frontier(step.q,false,AHC068_RIDER?mark.data():nullptr)[0];''')
put('''            int score=2*step.merit+follow.merit;''','''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;''')
a.output.write_text(s)
