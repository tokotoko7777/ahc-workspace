from pathlib import Path
import sys
src,out=map(Path,sys.argv[1:])
s=src.read_text()
i=s.index('namespace floor17 {')
pre,s=s[:i],s[i:]
def put(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
put('''        const Floor* lower[2]{&open(date[0],opens[0]),&open(date[1],opens[1])};''','''        const Floor* lower[2]{&open(date[0],opens[0]),&open(date[1],opens[1])};
        const Edge* close_edge[2]{closes[0]<0?nullptr:&g.e[closes[0]],closes[1]<0?nullptr:&g.e[closes[1]]};''')
put('''            sparse17::ledger(sys,old,date[j],opens[j],closes[j],z,stats.update);
            ++proof.plain_parts;''','''            ++proof.plain_parts;
            // Cached |d(u)-d(v)| test is already computed as the lower bound.
            // If the chosen shortest tree uses no removed edge, every current
            // path is still feasible. Nonnegative reduced cost on the newly
            // opened edge rules out any strict improvement.
            if(!(lower[j]->improves&(1u<<i))){
                const auto e=close_edge[j];
                if(!e||(old.parent[e->a]!=closes[j]&&old.parent[e->b]!=closes[j])){
                    z.changed=false;z.connected=true;z.sum=old.sum;
                    ++stats.update.calls;++stats.update.skips;
                    return;
                }
            }
            sparse17::ledger(sys,old,date[j],opens[j],closes[j],z,stats.update);''')
out.write_text(pre+s)
