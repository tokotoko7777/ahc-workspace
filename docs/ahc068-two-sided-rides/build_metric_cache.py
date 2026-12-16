from pathlib import Path
import sys
src,out=map(Path,sys.argv[1:3]);s=src.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
# Do not compute caches from an unreplayed root: the prefix constructor sets
# up positions before this point in the same solve() as a fresh run.
put('''    array<uint32_t,N> live_row,live_col;''','''    int16_t current[V]{};
    if(wide)for(int u=0;u<V;++u)current[u]=gd[u][at[u]];
    auto exchange=[&](int a,int b){
       swap(at[a],at[b]);
       if(wide){current[a]=gd[a][at[a]];current[b]=gd[b][at[b]];}
    };
    array<uint32_t,N> live_row,live_col;''')
put('''          if(wide)z=int(gd[a][u])+gd[b][v]-gd[a][v]-gd[b][u];''','''          if(wide)z=int(current[a])+current[b]-gd[a][v]-gd[b][u];''')
put('''               swap(at[a],at[b]);
            });''','''               exchange(a,b);
            });''')
put('''            visit_pairs(step.op,[&](int a,int b){swap(at[a],at[b]);});''','''            visit_pairs(step.op,[&](int a,int b){exchange(a,b);});''')
put('''          swap(at[a],at[b]);pos[at[a]]=a;pos[at[b]]=b;''','''          exchange(a,b);pos[at[a]]=a;pos[at[b]]=b;''')
out.write_text(s)
