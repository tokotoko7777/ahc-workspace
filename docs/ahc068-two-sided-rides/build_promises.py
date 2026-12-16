from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2),default=1)
a=p.parse_args();s=a.source.read_text();s=f'#define AHC068_PROMISE {a.style}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''','''      auto direct=[&](int from,int card,int cut){
           if(from==card)return false;
           if(from/N!=card/N&&from%N!=card%N)return false;
           const int d=from/N!=card/N,x=d?from/N:from%N,y=d?card/N:card%N;
           int L=lo[from][d],R=hi[from][d];
           if(cut>=0&&(d?from%N==cut%N:from/N==cut/N)){
              const int t=d?cut/N:cut%N;
              if(t<x)L=max(L,t+1);else if(t>x)R=min(R,t);
           }
           return L<=y&&y<R&&2*abs(x-y)<=R-L;
      };
      int secondary_cells[V]{},generation=0;
      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''')
put('''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;
            if(AHC068_PROFILE>0){''','''            int score=(AHC068_RIDER>=2?1:2)*step.merit+follow.merit;
            // Inspect only the operation support, because every other card
            // remains where it started. Check next active lanes, accounting
            // for the primary target's next freeze when it already arrives.
            if(AHC068_PROMISE==1||step.op.h*step.op.w+follow.op.h*follow.op.w>=25){
               ++generation;
               const int removed=(follow.q==target?target:-1);
               auto station=[&](int v){
                   if(secondary_cells[v]==generation)return;
                   secondary_cells[v]=generation;
                   int destiny=at[TriplePoint::at(follow.op,v)];
                   // The current board is after the first but before the second.
                   const int before=pos[destiny];
                   if(destiny==target) return;
                   const int after=v;
                   if(before==after)return;
                   score+=(AHC068_PROMISE==2?5:3)*(direct(after,destiny,removed)-direct(before,destiny,-1));
                   score+=(AHC068_PROMISE==2?5:3)*((after==destiny)-(before==destiny));
               };
               places(step.op,station);places(follow.op,station);
            }
            if(AHC068_PROFILE>0){''')
put('''  template<class F> static void places''','''  struct TriplePoint{
    static int at(const Op& o,int x){
        int y=x/N,c=x%N;
        if(y<o.r||y>=o.r+o.h||c<o.c||c>=o.c+o.w)return x;
        if(o.d=='V'){int k=o.h/2;return y<o.r+k?x+k*N:x-k*N;}
        int k=o.w/2;return c<o.c+k?x+k:x-k;
    }
  };
  template<class F> static void places''')
a.output.write_text(s)
