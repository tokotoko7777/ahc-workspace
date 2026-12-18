from pathlib import Path
import hashlib
f=Path('pub/candidate_composed_v3.cpp')
s=f.read_text()
tag='season23::ConnectedPhases state(alt.s,2);'
before='const int solmode=(arm>=6?7:arm==5?2:1);'
assert s.count(tag)==1 and s.count(before)==1
v={
 'composed-minus-prefix.cpp':'#define AHC23_FORCE_SCALAR_STOCK 1\n'+s,
 'composed-minus-cuts.cpp':s.replace(tag,tag.replace('2);','0);')),
 'composed-minus-early-cell-dp.cpp':s.replace(before,before.replace('?7:', '?2:')),
}
for p,a in v.items():
 q=Path('src',p); q.write_text(a)
 print(q,hashlib.sha256(q.read_bytes()).hexdigest())
