#!/usr/bin/env python3
from pathlib import Path
import argparse,collections as C,csv,hashlib,json,math,statistics as S,subprocess,os
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--binary',type=Path,default=Path('bin/tetra48_tape'))
a=p.parse_args();assert os.sched_getaffinity(0)=={6};a.out.mkdir(parents=True,exist_ok=False)
label='mode q serial T D mixed asked skip_pure skip_budget not_asked late forced pours left_units ops toggles seam_open seam_cut refill_close lost_weight lost_value feasible_sum color_error free_min_sum caps_min_sum estimate cpu wall rss discard'.split()
def input_values(path):
 b=path.read_bytes()
 # Floats independently approximate decimal input for delivered-CMY verification.
 rows=b.splitlines();n,k,h,t,d=map(int,rows[0].split())
 assert n==20 and k==4 and h==1000
 V=[tuple(map(float,r.split())) for r in rows[1:]]
 return b,V[:4],V[4:],t,d
def pathcount(q,C):
 def two(y,u,v):return max(0,min(u,y)-max(0,y-v)+1)
 return sum(two(ell,C[0],C[1])*two(q-ell,C[2],C[3]) for ell in range(q+1))
def score(file,meta,axis,goals):
 q=meta['q'];actual=[0]*4;visits=[0]*4;mix=puredel=0;error=0.;tall=[]
 ts=list(csv.DictReader(file.open(),delimiter='\t'));assert len(ts)==len(goals)==1000
 for i,(r,target) in enumerate(zip(ts,goals,strict=True)):
  r={v:int(k) for v,k in r.items()};assert r['i']==i
  ready=[q-x%q for x in actual]
  assert [r[f'cap{k}'] for k in range(4)]==ready
  w=[r[f'w{k}'] for k in range(4)];k=r['pure'];typ=r['type']
  if typ==0:
   assert sum(w)==q and all(0<=y<=x for y,x in zip(w,ready,strict=True))
   x=tuple(sum(c*color[a] for c,color in zip(w,axis,strict=True))/q for a in range(3))
   dops=dp=-1
   for j,d in enumerate(w):
    if d:
     dops+=2-int(d==ready[j])+2*int(ready[j]==q)-int(actual[j]==0)
     dp+=int(ready[j]==q);visits[j]+=1;actual[j]+=d
   assert r['ops_delta']==dops and r['pours_delta']==dp
   mix+=1
  else:
   assert w==[0]*4
   x=axis[k];assert r['ops_delta']==r['pours_delta']==0
   assert math.dist(x,target)<=min(math.dist(s,target) for s in axis)+1e-12
   puredel+=1
  dist=math.dist(x,target);error+=dist
  assert math.isclose(dist,math.sqrt(r['cost2'])/(q*1e5),abs_tol=1e-10,rel_tol=0.0)
  if meta['mode']=='diag':
   assert r['possible']==pathcount(q,ready) and r['uncon2']>=0 and r['con2']>=r['uncon2']
  tall.append((tuple(w),typ,r['con2'],r['cost2']))
 fills=cut=release=openwalls=0;left=0
 for j,u in enumerate(actual):
  if u:
   k=-(-u//q);fills+=k;release+=k-1;openwalls+=visits[j];cut+=visits[j]-u//q
   left+=k*q-u
 pours=puredel+fills;toggles=cut+release+openwalls
 assert (meta['mixed'],meta['left_units'],meta['pours'],meta['toggles'],meta['ops'])==(mix,left,pours,toggles,pours+toggles+1000)
 assert meta['ops']<=meta['T'] and meta['discard']==0
 assert meta['estimate']==1+meta['D']*(pours-1000)+math.floor(error*1e4+.5)
 assert math.isclose(meta['color_error'],error,abs_tol=1e-8,rel_tol=0.0)
 return tall
keys=[]
with (a.out/'stats.tsv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=['cohort','case','seed',*label,'sha256'],delimiter='\t',lineterminator='\n');w.writeheader();f.flush()
 for group in a.cohorts:
  for v in csv.DictReader((group/'meta.csv').open()):
   tok=v['file'];name=f'{group.name}.{tok}'
   raw,axis,goals,T,D=input_values(group/'in'/(tok+'.txt'))
   assert hashlib.sha256(raw).hexdigest()==v['sha256']
   j=len(keys);keys.append(name)
   order=[('brute',19),('fast',95),('fast',19),('brute',95)]
   order=order[j%4:]+order[:j%4]
   if j%2:order.reverse()
   allstats={};plans={}
   for kind,q in [('diag',19),('diag',95),*order]:
    f0=a.out/(name+f'.{kind}{q}.tsv')
    x=subprocess.run([a.binary,kind,str(q),'0' if kind=='diag' else '180',f0,str(j)],
                     input=raw,capture_output=True,check=True,timeout=8)
    assert not x.stderr,x.stderr
    r=dict(zip(label,x.stdout.decode().strip().split('\t'),strict=True))
    for k in label:
     if k=='mode':continue
     r[k]=float(r[k]) if k in ('color_error','free_min_sum','caps_min_sum','cpu','wall') else int(r[k])
    assert r['mode']==kind and r['q']==q and r['T']==T and r['D']==D and r['serial']==j
    y=score(f0,r,axis,goals);plans[kind,q]=y
    if kind!='diag':
     n=r['asked'];assert y[:n]==plans['diag',q][:n] and all(q0[1]==3 for q0 in y[n:])
    allstats[kind,q]=r
    w.writerow(dict(cohort=group.name,case=tok,seed=v['seed'],**r,sha256=hashlib.sha256(f0.read_bytes()).hexdigest()));f.flush()
   print(name,'verified six numerical tapes',flush=True)
assert len(keys)==11
