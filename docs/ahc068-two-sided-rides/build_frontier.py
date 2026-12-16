from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--bitset',type=int,choices=(0,1),default=1);a=p.parse_args()
s=a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
s=f'#define AHC068_MASK_FRONTIER {a.bitset}\n'+s
l=s.index('''      array<array<int,2>,V> lo,hi;
      if(strip){''')
r=s.index('''      const int source=pos[target];''',l)
block=s[l:r]
assert block.count('if(strip){')==1
block=block.replace('      ','    ',1)
s=s[:l]+s[r:]
put('''    array<bool,V> active;active.fill(true);
    vector<Op> out;''','''    array<bool,V> active;active.fill(true);
    vector<Op> out;
'''+block+'''    array<uint32_t,N> live_row,live_col;
    live_row.fill((1u<<N)-1);live_col.fill((1u<<N)-1);
    auto freeze=[&](int p){
       assert(active[p]);active[p]=false;
       const int y=p/N,x=p%N;
       live_row[y]&=~(1u<<x);live_col[x]&=~(1u<<y);
       if(!strip)return;
       // Before deletion these slots were exactly the two wall-free active
       // intervals through p. No interval in another lane can change.
       for(int c=lo[p][0];c<x;++c)hi[y*N+c][0]=x;
       for(int c=x+1;c<hi[p][0];++c)lo[y*N+c][0]=x+1;
       for(int r=lo[p][1];r<y;++r)hi[r*N+x][1]=y;
       for(int r=y+1;r<hi[p][1];++r)lo[r*N+x][1]=y+1;
    };
''')
put('''      if(pos[target]==target){active[target]=false;continue;}''','''      if(pos[target]==target){freeze(target);continue;}''')
put('''      active[target]=false;
    }''','''      freeze(target);
    }''')
put('''      int count=1;
      for(int head=0;head<count&&parent[source]<0;++head){
        ++layers;
        const int p=queue[head];
        auto add=[&](int u){if(parent[u]<0&&active[u]){parent[u]=p;layer[u]=layer[p]+1;queue[count++]=u;}};''',
'''      int count=1;
      auto unseen_rows=live_row,unseen_cols=live_col;
      if constexpr(AHC068_MASK_FRONTIER){
        unseen_rows[target/N]&=~(1u<<(target%N));
        unseen_cols[target%N]&=~(1u<<(target/N));
      }
      for(int head=0;head<count&&parent[source]<0;++head){
        ++layers;
        const int p=queue[head];
        auto add=[&](int u){
           if(parent[u]>=0||!active[u])return;
           parent[u]=p;layer[u]=layer[p]+1;queue[count++]=u;
           if constexpr(AHC068_MASK_FRONTIER){
             unseen_rows[u/N]&=~(1u<<(u%N));
             unseen_cols[u%N]&=~(1u<<(u/N));
           }
        };''')
put('''          for(int z=max(lo[p][d],coord-radius);z<min(hi[p][d],coord+radius+1);++z)
            if(z!=coord)add(p+(z-coord)*step);''','''          const int begin=max(lo[p][d],coord-radius),end=min(hi[p][d],coord+radius+1);
          if constexpr(AHC068_MASK_FRONTIER){
            unsigned bits=(d?unseen_cols[p%N]:unseen_rows[p/N])&((1u<<end)-(1u<<begin));
            while(bits){const int z=__builtin_ctz(bits);bits&=bits-1;add(p+(z-coord)*step);}
          }else{
            for(int z=begin;z<end;++z)if(z!=coord)add(p+(z-coord)*step);
          }''')
a.output.write_text(s)
