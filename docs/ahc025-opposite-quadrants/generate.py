"""Create a separate diagnostic copy; do not change the incumbent or its source path."""
from pathlib import Path
import hashlib
sha=lambda b:hashlib.sha256(b).hexdigest()
src=Path('../ford-gate/solver.cpp').read_text()
assert sha(src.encode())=='9fe9db66d9043306314132781a10b39d702de7d168d9baa2625c7a5e7e8b091f'
a=src.index('struct JointGain {');b=src.index('struct Proposed{',a)
Path('tests/reference.inc').write_text(src[a:b])
header=Path('library/opposite-quadrants.hpp').read_text().replace('#pragma once','')
j=src.index('// The old schedule finishes first.')
base=src[:j]+header+src[j:]
def mutate(price,cache):
 a=base.index('// The old schedule finishes first.')
 head,tail=base[:a],base[a:]
 def replace(old,new):
  nonlocal tail
  assert tail.count(old)==1,old
  tail=tail.replace(old,new)
 if price:
  replace('''                for(int dir:{-1,1}){''','''                if(u==unknown&&v==unknown){
                    const auto qr=ahc::OppositeQuadrants::both(zt,zf,corr);
                    expected+=st*sf*qr.negative;
                    expected+=st*sf*qr.positive;
                }else for(int dir:{-1,1}){''')
 if cache:
  replace('struct Slot { shared25::Pool p; int misses=0; };','struct Slot { shared25::Pool p; int misses=0; double risk=0; };')
  replace('const double risk=forest025::contrastVar(s.p.H,s.p.L,model);','const double risk=s.risk=forest025::contrastVar(s.p.H,s.p.L,model);')
  replace('const double vg=forest025::contrastVar(p.H,p.L,model);','const double vg=s.risk;')
 return head+tail
for name,x,y in [('pair',True,False),('risk',False,True),('speed',True,True)]:
 p=Path(name+'.cpp')
 data=mutate(x,y)
 assert not p.exists()or p.read_text()==data
 p.write_text(data);print(name,sha(p.read_bytes()))
