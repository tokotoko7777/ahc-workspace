#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('output',type=Path)
p.add_argument('--start',type=int,default=0)
p.add_argument('--work',type=int,default=75000)
p.add_argument('--blocks',type=int,default=1300)
p.add_argument('--orientation',type=int,default=0)
p.add_argument('--half',type=int,default=0)
p.add_argument('--bundle',type=int,default=0)
p.add_argument('--rankfast',action='store_true')
p.add_argument('--extreme',type=int,default=0)
p.add_argument('--difference',type=int,default=0)
p.add_argument('--check',action='store_true')
p.add_argument('--trace',action='store_true')
v=p.parse_args()
r=Path(__file__).resolve().parent
s=(r/'parents/incumbent.cpp').read_text()
a=(r/'library/small_assignment.hpp').read_text()
a='\n'.join(l for l in a.splitlines() if not l.startswith('#pragma once'))
x=s.index('#ifndef AHC025_CERT_TEST\nint main()')
b=(r/'library/capacitated_batch.hpp').read_text()
b='\n'.join(l for l in b.splitlines() if not l.startswith('#pragma once'))
start=(r/'start.inc').read_text()
start=start.replace('    void refine(', (r/'spread.inc').read_text()+'\n    void refine(')
fused=(r/'fused.inc').read_text()
fused=fused.replace('/* MIXED */',(r/'fused_mixed.inc').read_text())
s=s[:x]+a+'\n'+b+'\n'+start+'\n'+(r/'risk.inc').read_text()+'\n'+(r/'recourse.inc').read_text()+'\n'+(r/'library/own_hungarian.hpp').read_text()+'\n'+fused+'\n'+s[x:]
y='forest025::posteriorStart(b,*calibrated,rng,stop,75000);'
assert s.count(y)==1
s=s.replace(y,'''if constexpr(J25_START==7){
            forest025::posteriorStart(b,*calibrated,rng,stop,J25_START_ITERS);
            jrisk25::refine(b,*calibrated,rng,J25_BLOCK_STEPS,stop);
        }else if constexpr(J25_START==8||J25_START==9){
            jrec25::start(b,*calibrated,*graph,rng,stop);
        }else if constexpr(J25_START>=11){
            jfused25::start(b,*calibrated,rng,stop);
        }else jstart25::start(b,*calibrated,rng,stop);''')
x='    cert::stats.ranks=q-scale.queries;'
assert s.count(x)==1
s=s.replace(x,'''#if J25_TRACE
    if(low&&J25_START>=11) {
        auto z=jfused25::info;
        std::cerr<<"J25FUSED "<<z.f<<' '<<z.different<<' '<<z.accepted<<' '<<z.pairing<<' '<<z.first<<' '<<z.end<<'\\n';
    }
    if(low&&(J25_START==8||J25_START==9)) {
        auto z=jrec25::log;
        std::cerr<<"J25REC "<<z.potential<<' '<<z.winner<<' '<<z.parentBetter<<' '<<z.expected<<' '<<z.pred<<'\\n';
    }
    if(low&&J25_START==7) {
        auto z=jrisk25::info;
        std::cerr<<"J25RISK "<<z.considered<<' '<<z.taken<<' '<<z.saves<<' '<<z.start<<' '<<z.end<<'\\n';
    }
    if(low) std::cerr<<"JOINT "<<jstart25::info.attempts<<' '<<jstart25::info.improve<<' '<<jstart25::info.multi<<' '<<jstart25::info.starts<<' '<<jstart25::info.before<<' '<<jstart25::info.after<<'\\n';
#endif
'''+x)
if v.orientation:
    import orient_edit
    s=orient_edit.add(s,r,v.orientation)
if v.half:
    import half_edit
    s=half_edit.add(s)
if v.bundle:
    import bundle_edit
    s=bundle_edit.add(s)
if v.rankfast:
    import rankfast
    s=rankfast.add(s,r)
if v.extreme:
    import extreme_edit
    s=extreme_edit.add(s)
if v.difference:
    import difference_edit
    s=difference_edit.add(s,r)
defs=f'#define J25_START {v.start}\n#define J25_START_ITERS {v.work}\n#define J25_BLOCK_STEPS {v.blocks}\n#define J25_ORIENTATION {v.orientation}\n#define J25_HALF {v.half}\n#define J25_BUNDLE {v.bundle}\n#define J25_EXTREME {v.extreme}\n#define J25_DIFF {v.difference}\n#define J25_TRACE {int(v.trace)}\n'
if v.check:defs+='#define J25_START_CHECK 1\n#define J25_RANKFAST_CHECK 1\n'
if v.trace:defs+='#define AHC025_CERT_DIAGNOSTICS\n'
v.output.write_text(defs+s)
