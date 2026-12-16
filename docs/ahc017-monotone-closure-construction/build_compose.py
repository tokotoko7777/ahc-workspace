#!/usr/bin/env python3
"""Compose separately evaluated root epochs and a destination-only exact cache."""
import argparse
from pathlib import Path
p=Path(__file__).resolve().parent
a=argparse.ArgumentParser();a.add_argument('--prefix',action='store_true');args=a.parse_args()
s=(p/('engine-destination-prefix.cpp' if args.prefix else 'engine-destination-bound.cpp')).read_text()
r=(p/'engine-impact-rotate.cpp').read_text()
lo=r.index('#ifndef AHC017_ROTATE\n');hi=r.index('namespace floor17 {\nstruct Floor',lo)
rot=r[lo:hi]
label='namespace floor17 {\nstruct Floor'
s=s.replace(label,rot+label)
lo=s.index(label);hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
r2=r[r.index(label):r.index('#ifndef AHC017_NO_MAIN',r.index(label))]
def span(v,a,b):
 i=v.index(a);j=v.index(b,i)
 return v[i:j]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put(span(t,'static std::vector<int> search','    std::vector<int> x=start'),
    span(r2,'static std::vector<int> search','    std::vector<int> x=start'))
put(span(t,'    Distances sys','    auto open='),
    span(r2,'    Distances sys','    auto open='))
put('''    for(;AHC017_FIXED_PROPOSALS?stats.proposals<AHC017_FIXED_PROPOSALS:SearchClock::now()<stop;){
        const bool guided''','''    '''+span(r2,'const auto begin=SearchClock::now(),middle','        const bool guided')+'        const bool guided')
s=s[:lo]+t+s[hi:]
a='floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)'
assert s.count(a)==1
s=s.replace(a,a[:-1]+',xy)')
a='''        res=guard_output(g,sources,start,candidate,end,stats);'''
assert s.count(a)==1
s=s.replace(a,'''        if constexpr(AHC017_ROTATE)res=rot17::guard(g,sources,start,candidate,end,stats);
        else res=guard_output(g,sources,start,candidate,end,stats);''')
a='    std::uint64_t hash=1469598103934665603ULL;'
b=span(r,'    const auto& r2=rot17::stat;','    std::uint64_t hash=1469598103934665603ULL;')
assert s.count(a)==1
s=s.replace(a,b+a)
(p/('engine-compose-prefix.cpp' if args.prefix else 'engine-compose.cpp')).write_text(s)
