from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--weight',type=int,default=11);p.add_argument('--reuse',type=int,choices=(0,1),default=1)
p.add_argument('--audit',type=int,choices=(0,1),default=0)
a=p.parse_args();s=a.source.read_text();s=f'#define AHC068_NEXT_VALUE {a.weight}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''#define AHC068_SUFFIX_REUSE 1''',f'#define AHC068_SUFFIX_REUSE {a.reuse}') if '#define AHC068_SUFFIX_REUSE 1' in s else None
put('''#define AHC068_SUFFIX_AUDIT 0''',f'#define AHC068_SUFFIX_AUDIT {a.audit}') if '#define AHC068_SUFFIX_AUDIT 0' in s else None
put('''      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''','''      const int successor=(!adaptive&&ii+1<V)?order[ii+1]:-1;
      auto where_after=[&](const Op& o,int u){
          const int y=u/N,x=u%N;
          if(y<o.r||y>=o.r+o.h||x<o.c||x>=o.c+o.w)return u;
          if(o.d=='V'){const int a=o.h/2;return y<o.r+a?u+a*N:u-a*N;}
          const int a=o.w/2;return x<o.c+a?u+a:u-a;
      };
      auto next_risk=[&](int p0,int q){
          if(p0==q)return 0;
          if(p0==target)return 3;
          if(p0/N!=q/N&&p0%N!=q%N)return 3;
          const int axis=p0/N!=q/N,x=axis?p0/N:p0%N,y=axis?q/N:q%N;
          int L=lo[p0][axis],R=hi[p0][axis];
          if(axis?p0%N==target%N:p0/N==target/N){
             const int t=axis?target/N:target%N;
             // If p0==target the other card disappeared, which is excluded by
             // the theoretical guarantee that both planned moves place target.
             if(t>=x)R=min(R,t);else L=max(L,t+1);
          }
          return (L<=y&&y<R&&2*abs(x-y)<=R-L)?1:3;
      };
      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''')
put('''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;''','''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;
            if(successor>=0&&follow.q==target){
               const int before=pos[successor],after=where_after(follow.op,where_after(step.op,before));
               assert(after!=target);
               score+=AHC068_NEXT_VALUE*(next_risk(before,successor)-next_risk(after,successor));
            }''')
if '        if(from>0)p.order=t.order;' in s:
 put('''                if(cut==V)continue;
                ++stats.attempt;''','''                if(cut==V)continue;
                // The last preceding target reads its successor. Matching the
                // frozen prefix's target labels alone does not preserve it.
                cut=max(0,cut-1);
                ++stats.attempt;''')
a.output.write_text(s)
