#!/usr/bin/env python3
"""Add signed boundary certificate on top of the protected pure prototype."""
from pathlib import Path
import hashlib,sys
h=Path(__file__).resolve().parent
src=Path(sys.argv[1])
assert hashlib.sha256(src.read_bytes()).hexdigest()=='99faf4500c72590e114c9de7fa63b28685d3f7da0a1ce4b8b2bb000d793566bd'
s=src.read_text()
a=s.index('static void ledger_shift(Distances& sys,')
b=s.index('\nstatic void ledger(Distances& sys,',a)
x=s[a:b]
def fix(a,b):
    global x
    assert x.count(a)==1,a
    x=x.replace(a,b)
fix('const bool certify=open<0&&close>=0;','''const bool certify=close>=0;
        const bool mixed=open>=0;
        if(mixed)++shift17::stat.mixed;
        ahc::interval_subtree_shift<int> interval;''')
fix('''                if(sys.days[a.id]!=day&&(k<lo||k>=hi)&&old.dist[a.to]+a.w<best){
                    best=old.dist[a.to]+a.w;e=a.id;
                }''','''                if(sys.days[a.id]!=day&&(k<lo||k>=hi)){
                    if(mixed)interval.offer(old.dist[u],old.dist[a.to],a.w,i==lo);
                    if(old.dist[a.to]+a.w<best){best=old.dist[a.to]+a.w;e=a.id;}
                }''')
fix('                    reduction.offer(old.dist[u],best,i==lo);', '                    if(!mixed)reduction.offer(old.dist[u],best,i==lo);')
fix('''            if(reduction.exact()){
                const int add=reduction.delta();''','''            const int add=mixed?interval.hi:reduction.best;
            const auto label=[&](int v){
                const int at=old.tin[v];
                return old.dist[v]+((at>=lo&&at<hi)?add:0);
            };
            bool exact=mixed?interval.exact():reduction.exact();
            if(exact&&mixed){
                const auto z=g.e[open];
                // All pre-existing arcs are feasible by the two-sided
                // boundary interval. A new edge entirely within one side
                // imposes an additional inequality, too.
                exact=std::abs(label(z.a)-label(z.b))<=z.w;
                if(!exact)++shift17::stat.mixed_open_miss;
            }
            if(exact){
                if(mixed){
                    ++shift17::stat.mixed_hit;
                    shift17::stat.negative+=add<0;
                    const auto z=g.e[open];
                    const int da=p.dist[z.a],db=p.dist[z.b];
                    // Replay the original explicit opening relaxation, but
                    // store it only if it already supplies the final label.
                    // Otherwise the subsequent true tight parent replaces it.
                    if(da+z.w<db&&da+z.w==label(z.b)){
                        p.dist[z.b]=da+z.w;p.parent[z.b]=open;++shift17::stat.seed_open;
                    }else if(db+z.w<da&&db+z.w==label(z.a)){
                        p.dist[z.a]=db+z.w;p.parent[z.a]=open;++shift17::stat.seed_open;
                    }
                }''')
fix('shift17::stat.unsupported+=!reduction.incoming;', 'shift17::stat.unsupported+=mixed?!interval.incoming:!reduction.incoming;')
s=s[:a]+x+s[b:]
s=s.replace('if(arm==0||open>=0){','if(arm==0||(open>=0&&arm<3)){')
s=s.replace('if(arm>=2){','if(arm==2||arm==4){')
s=s.replace('namespace shift17 {',(h/'interval_subtree_shift.hpp').read_text().replace('#pragma once\n','')+'\nnamespace shift17 {',1)
p='    long long checked=0,dist_mismatch=0,'
assert s.count(p)==1
s=s.replace(p,'    long long mixed=0,mixed_hit=0,mixed_open_miss=0,seed_open=0,negative=0;\n'+p)
p='        <<" shift_cmp="<<p.checked'
assert s.count(p)==1
s=s.replace(p,'''        <<" shift_mixed="<<p.mixed<<" shift_mixed_hit="<<p.mixed_hit<<" shift_mixed_open_miss="<<p.mixed_open_miss
        <<" shift_seed_open="<<p.seed_open<<" shift_negative="<<p.negative
'''+p)
Path(sys.argv[2]).write_text(s)
