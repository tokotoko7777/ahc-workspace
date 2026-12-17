#!/usr/bin/env python3
"""Post-run only: decompose fixed-partition regret into exact MST exchanges.
Do not import or execute this program from a solver, initializer, selection, or gate.
"""
import argparse,csv,gzip,json,math
from pathlib import Path
from collections import defaultdict
from verify_path_certificate import mst
p=argparse.ArgumentParser()
p.add_argument('rows',nargs='+',type=Path)
p.add_argument('--out',type=Path,required=True)
x=p.parse_args()
base=Path(__file__).resolve().parent.parent
def edge(a,b):return min(a,b),max(a,b)
tables=[]
for file in x.rows:
 for row in csv.DictReader(file.open()):
  s=file.stem.split('-',1)[-1];i=row['file']
  inp=(base/'dev'/s/'in'/(i+'.txt')).read_bytes()
  log=gzip.decompress((base/'raw'/file.stem/f'{i}-{row["arm"]}.out.gz').read_bytes())
  n,m,Q,L,W=map(int,inp.splitlines()[0].split())
  sz=list(map(int,inp.splitlines()[1].split()))
  xy=[tuple(map(int,q.split())) for q in inp.splitlines()[n+2:]]
  def w(a,b):
    return math.isqrt((xy[a][0]-xy[b][0])**2+(xy[a][1]-xy[b][1])**2)
  def key(e):return (w(*e),*e)
  a=log.splitlines();qn=a.index(b'!');j=qn+1
  questions=[set(map(int,q.split()[2:])) for q in a[:qn]]
  tape=[]
  home=[[] for _ in range(n)]
  for s,T in enumerate(questions):
    E=[(v,u) for v,u,t in mst(T,xy)]
    adj=defaultdict(list)
    for u,v in E:adj[u].append(v);adj[v].append(u)
    tape.append(adj)
    for v in T:home[v].append(s)
  def path(A,src,dst):
    st=[src];prev={src:-1}
    while st:
      a=st.pop()
      if a==dst:break
      for b in A[a]:
        if b not in prev:prev[b]=a;st.append(b)
    z=[]
    while dst!=src:
      u=prev[dst];z.append(edge(dst,u));dst=u
    return z
  def cert(old,new,adj):
    return new in path(adj,*old)
  def minimum_shape(old,new):
    S=set(old+new);E=mst(S,xy)
    adj=defaultdict(list)
    for u,v,d in E:adj[u].append(v);adj[v].append(u)
    return cert(old,new,adj)
  def chain3(old,new):
    if set(old)&set(new):return False
    for u in old:
      for v in new:
        step=edge(u,v)
        if key(old)>key(step)>key(new) and minimum_shape(old,step) and minimum_shape(step,new):return True
    return False
  fields=['delta','steps','old_covered','endpoints_covered','cert_visible','shares_endpoint','minimum_shape','chain3','missed_all',
          'minimum_shape_legal_L','two_triangles_legal_L']
  r=dict(input=i,seed=row['seed'],l=L,m=m,kind=file.stem,**dict.fromkeys(fields,0))
  for group in sz:
    ids=list(map(int,a[j].split()))
    have={edge(*map(int,e.split())) for e in a[j+1:j+group]}
    j+=group
    if group<=L:continue
    want=[(v,u) for v,u,t in mst(ids,xy)]
    live=defaultdict(list)
    for u,v in have:live[u].append(v);live[v].append(u)
    for ne in want:
      if ne in have:continue
      dropped=max(path(live,*ne),key=key)
      assert key(dropped)>key(ne)
      have.remove(dropped);have.add(ne)
      u,v=dropped;live[u].remove(v);live[v].remove(u)
      u,v=ne;live[u].append(v);live[v].append(u)
      d=w(*dropped)-w(*ne)
      assert d>=0
      if not d:continue
      seen=[i for i in home[dropped[0]] if dropped[1] in questions[i]]
      both=[i for i in seen if set(ne)<=questions[i]]
      shown=any(cert(dropped,ne,tape[i]) for i in both)
      shape=minimum_shape(dropped,ne)
      chain=chain3(dropped,ne)
      for k,v in [('delta',True),('old_covered',bool(seen)),('endpoints_covered',bool(both)),('cert_visible',shown),
                  ('shares_endpoint',bool(set(dropped)&set(ne))),('minimum_shape',shape),('chain3',chain),
                  ('missed_all',not seen),('minimum_shape_legal_L',shape and len(set(dropped+ne))<=L),
                  ('two_triangles_legal_L',chain and L>=3)]:
        r[k]+=v*d
      r['steps']+=1
    assert have==set(want)
  assert r['delta']==int(row['big_regret'])
  tables.append(r)
x.out.write_text(json.dumps(tables,indent=2)+'\n')
for lo,hi in [(3,3),(4,6),(3,6)]:
 rows=[r for r in tables if lo<=r['l']<=hi]
 print((lo,hi),len(rows),{k:sum(r[k] for r in rows) for k in fields})
