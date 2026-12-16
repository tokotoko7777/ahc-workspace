#!/usr/bin/env python3
from bench import fields,loads,replay,parse_query
from pathlib import Path
import argparse,csv,json,subprocess,re
p=argparse.ArgumentParser()
p.add_argument('vis',type=Path);p.add_argument('cohort',type=Path)
p.add_argument('exe',type=Path);p.add_argument('output',type=Path);p.add_argument('--union',action='store_true');a=p.parse_args()
s=lambda v:(v>0)-(v<0)
tests=0
for G in range(-300,301):
 for T in range(-400,401):
  if not T or s(T)!=s(G):continue
  post=G-2*T
  if not post or s(post)==s(T):
    assert s(G-T)==s(T) and 2*T*(G-T)>0
  n=abs(T)
  for u in [T-s(T)*n//2,T+s(T)*n//2]:
    if not u or s(u)!=s(T):continue
    if abs(u)<=n and abs(2*T)<=abs(G):assert 2*u*(G-u)<=2*T*(G-T)
    if abs(u)>=n and abs(2*T)>=abs(G):assert 2*u*(G-u)<=2*T*(G-T)
  tests+=1
print(tests,'synthetic midpoint sign and monotonic side checks',flush=True)
if a.union:
 verified=0
 for G in range(1,222):
  for T in range(1,57):
   for V in range(1,57):
    R=G-T-V;g=lambda t:2*t*(G-t)
    assert g(T)-g(V)==2*(T-V)*R
    if R>0:assert min(g(T),g(V),g(T+V))>0
    if R==0:assert g(T)==g(V)>0 and g(T+V)==0
    if R<0 and T>V:assert g(V)>g(T)
    verified+=1
 print(verified,'synthetic shared residual identities',flush=True)
rows=[]
for z in json.loads((a.cohort/'manifest.json').read_text())[::4][:20]:
 f=a.cohort/'in'/(z['file']+'.txt');raw=f.read_bytes()
 n,d,q,w=fields(raw)
 r=subprocess.run([a.vis.resolve(),a.exe.resolve()],input=raw,capture_output=True,timeout=3,check=True)
 score0=replay(raw,r.stdout)['absolute']
 assert int(re.search(rb'Score = (\d+)',r.stderr)[1])==score0
 state=None;seen=0;moves=0
 for l in r.stdout.splitlines():
  if l.startswith(b'#initial '):
    state=list(map(int,l.split()[1:]))
  elif l.startswith(b'#m '):
    aa,cc,xx,yy,*ids=map(int,l.split()[1:])
    old=loads(state,w,d);s0=sum(x*x for x in old)
    assert all(state[i]==aa for i in ids[:xx]) and all(state[i]==cc for i in ids[xx:])
    for i in ids[:xx]:state[i]=cc
    for i in ids[xx:]:state[i]=aa
    nv=loads(state,w,d)
    assert min(nv)>0
    assert sum(x*x for x in nv)<s0
    moves+=1
  elif not l.startswith(b'#'):
    if seen==q:assert list(map(int,l.split()))==state
    else:parse_query(l,n,w)
    seen+=1
 assert seen==q+1
 stat=re.search((rb'J25UNION' if a.union else rb'J25HALF')+rb' ([^\n]+)',r.stderr)
 rows.append(dict(z,moves=moves,score=score0,half=stat[1].decode()if stat else ''))
with a.output.open('w') as f:
 t=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');t.writeheader();t.writerows(rows)
print(len(rows),"development inputs with independently replayed strict repairs")
