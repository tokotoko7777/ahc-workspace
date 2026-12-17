"""Development-only diagnostic; weights are read by this checker, never by solvers."""
from pathlib import Path
import json,csv,hashlib
from run import exact,sha
from analyze import arm
data=[]
for p in ['A','B']:
 old,new=arm(p,'mix','solver'),arm(p,'static','solver')
 for a,b in zip(old,new,strict=True):
  inp=Path('dev',p,a['file']+'.txt').read_bytes();assert sha(inp)==a['input_sha256']==b['input_sha256']
  n,d,q,*items=map(int,inp.split());assert len(items)==n
  w=sorted(items,reverse=True);left=sum(items);m=d;large=[]
  for v in w:
   if v*m<=left:break
   large.append(v);left-=v;m-=1
  x,r=divmod(left,m);lb=exact(large+[x+1]*r+[x]*(m-r))
  u,v=map(int,[a['score'],b['score']]);assert 1<=lb<=min(u,v)
  data.append(dict(panel=p,file=a['file'],N=n,D=d,Q=q,major_items=len(large),lower=lb,old=u,new=v))
with Path('checks/lower-dev.csv').open('w')as f:
 t=csv.DictWriter(f,fieldnames=data[0],lineterminator='\n');t.writeheader();t.writerows(data)
out={}
for key,rows in [('all',data),('D3_7',[r for r in data if r['D']<=7]),('D8plus',[r for r in data if r['D']>=8]),
                 ('with_major',[r for r in data if r['major_items']]),('without_major',[r for r in data if not r['major_items']])]:
 z={k:sum(t[k]for t in rows)for k in ['lower','old','new']}
 z.update(n=len(rows),improve=sum(t['old']>t['new']for t in rows),equal=sum(t['old']==t['new']for t in rows),worse=sum(t['old']<t['new']for t in rows))
 z['raw_delta']=z['new']-z['old'];z['unavoidable_subtracted']=z['raw_delta']/(z['old']-z['lower'])
 out[key]=z;print(key,z)
Path('checks/lower-dev.json').write_text(json.dumps(out,indent=2)+'\n')
