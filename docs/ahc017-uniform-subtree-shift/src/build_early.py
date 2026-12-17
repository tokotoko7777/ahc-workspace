#!/usr/bin/env python3
"""Drop the certificate early, never repeat a boundary scan on failure."""
from pathlib import Path
import sys,hashlib
f=Path(sys.argv[1]);s=f.read_text()
assert hashlib.sha256(f.read_bytes()).hexdigest()=='6f3cdb01524900c2e1a597f8383fc889e6eb67b80f2912f2e20956c26a74048f'
a=s.index('static void ledger_shift(Distances& sys,')
b=s.index('\nstatic void ledger(Distances& sys,',a)
x=s[a:b].replace('static void ledger_shift(','static void ledger_early(',1)
def fix(a,b):
    global x
    assert x.count(a)==1,a
    x=x.replace(a,b)
fix('const bool certify=close>=0;','bool certify=close>=0;')
fix('''        if(certify){
            ++shift17::stat.eligible;shift17::stat.subtree+=hi-lo;
            shift17::stat.boundary_vertices+=hi-lo;
        }''','''        if(certify){
            ++shift17::stat.eligible;shift17::stat.subtree+=hi-lo;
            if(mixed){
                const auto a=g.e[open];
                const int u=old.tin[a.a],v=old.tin[a.b];
                if((lo<=u&&u<hi)==(lo<=v&&v<hi)&&std::abs(old.dist[a.a]-old.dist[a.b])>a.w){
                    certify=false;
                    ++shift17::stat.mixed_open_miss;++shift17::stat.miss;++shift17::stat.early;
                }
            }
        }''')
fix('if(certify)shift17::stat.boundary_arcs+=g.off[u+1]-g.off[u];','if(certify){++shift17::stat.boundary_vertices;shift17::stat.boundary_arcs+=g.off[u+1]-g.off[u];}')
fix('if(mixed)interval.offer(old.dist[u],old.dist[a.to],a.w,i==lo);','if(certify&&mixed)interval.offer(old.dist[u],old.dist[a.to],a.w,i==lo);')
fix('''                }else decrease(u,best,e);
            }
        }
        if(certify){''','''                }else decrease(u,best,e);
            }
            if(certify){
                const bool binary_fail=mixed?
                    (!interval.at_root||interval.hi<interval.root||interval.lo>interval.root):
                    (!reduction.at_root||reduction.best<reduction.root_best);
                if(binary_fail){
                    certify=false;
                    ++shift17::stat.miss;++shift17::stat.early;
                    shift17::stat.entries+=nseed;
                    for(int j=0;j<nseed;j++){const int v=seeds[j];heap.put({p.dist[v],v});}
                }
            }
        }
        if(certify){''')
s=s[:b]+x+s[b:]
p='    ledger_shift(sys,old,day,open,close,p,s);\n    if(arm==2||arm==4){'
assert s.count(p)==1
s=s.replace(p,'''    if(arm>=5)ledger_early(sys,old,day,open,close,p,s);
    else ledger_shift(sys,old,day,open,close,p,s);
    if(arm==2||arm==4||arm==6){''')
s=s.replace('seed_open=0,negative=0;', 'seed_open=0,negative=0,early=0;')
s=s.replace('        <<" shift_cmp="<<p.checked','        <<" shift_early="<<p.early<<" shift_cmp="<<p.checked')
Path(sys.argv[2]).write_text(s)
