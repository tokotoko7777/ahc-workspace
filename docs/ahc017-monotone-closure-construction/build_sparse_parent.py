#!/usr/bin/env python3
"""Keep the hot distance array direct; skip copying unused parent labels before exact speculative repair."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
a=s.index('static void ledger(Distances& sys')
b=s.index('\nstruct Profile {int guided=',a)
fn=s[a:b]
assert 'void ledger' in fn
fn=fn.replace('::Patch& p','parent17::Patch& p')
fn=fn.replace('p.changed=true;\n    std::copy_n(old.dist,g.n,p.dist);std::copy_n(old.parent,g.n,p.parent);',
              'p.changed=true;\n    p.changed_bits.fill(0);\n    std::copy_n(old.dist,g.n,p.dist);if constexpr(AHC017_PARENT_STATS)parent17::counters.copied+=g.n;')
fn=fn.replace('p.dist[v]=d;p.parent[v]=e;','p.set(v,d,e);').replace('p.dist[u]=INF_D;p.parent[u]=-1;','p.set(u,INF_D,-1);')
assert 'std::copy_n(old.parent' not in fn and 'p.parent[' not in fn
needle='namespace floor17 {\nstruct Floor'
assert s.count(needle)==1
s=s.replace(needle,(p/'parent_ledger.inc').read_text()+'\nnamespace parent17 {\n'+fn+'\n}\n'+needle)
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''static std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,''','''template<int mode> static std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,''')
put('''    std::vector<::Patch> patch(2*n);''','''    std::vector<std::conditional_t<mode!=0,parent17::Patch,::Patch>> patch(2*n);''')
put('''            sparse17::ledger(sys,old,date[j],opens[j],closes[j],z,stats.update);''','''            if constexpr(mode)parent17::ledger(sys,old,date[j],opens[j],closes[j],z,stats.update);
            else sparse17::ledger(sys,old,date[j],opens[j],closes[j],z,stats.update);''')
put('''            for(int i=0;i<n;++i)sys.commit(cache[date[j]*n+i],patch[2*i+j]);''','''            for(int i=0;i<n;++i){
                if constexpr(mode)
                    parent17::commit(sys,cache[date[j]*n+i],patch[2*i+j],mode);
                else sys.commit(cache[date[j]*n+i],patch[2*i+j]);
            }''')
s=s[:lo]+t+s[hi:]
s=s.replace("floor17::search(r,g,sources", "floor17::search<AHC017_PARENT_LEDGER>(r,g,sources")
a='''    std::uint64_t hash=1469598103934665603ULL;'''
assert s.count(a)==1
s=s.replace(a,'''    const auto& pl=parent17::counters;
    std::cerr<<"parent_copy="<<pl.copied<<" parent_writes="<<pl.parent_writes<<" parent_commit="<<pl.parent_commits
             <<" parent_tour="<<pl.trees<<" parent_unchanged="<<pl.unchanged_parents<<' ';
'''+a)
(p/'engine-parent-ledger.cpp').write_text(s)
