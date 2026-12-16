#!/usr/bin/env python3
import argparse,csv,hashlib,json,re,resource,subprocess,time
from pathlib import Path
from bench import replay,fields,loads,exact_score
p=argparse.ArgumentParser()
for n in ('tester','old','trace','shadow','cohort','dest'):p.add_argument(n,type=Path)
p.add_argument('--cpu',type=int,default=3)
a=p.parse_args()
srcs=json.loads((a.cohort/'manifest.json').read_text())
a.dest.mkdir(parents=True,exist_ok=False)
rr=a.dest/'raw';rr.mkdir()
f=(a.dest/'snapshots.csv').open('w')
mask=lambda ids:sum(1<<i for i in ids)
sha=lambda b:hashlib.sha256(b).hexdigest()
def run(cmd,src,timeout):
 t=time.perf_counter()
 cpu0=resource.getrusage(resource.RUSAGE_CHILDREN)
 r=subprocess.run(['taskset','-c',str(a.cpu),*[x.resolve() if isinstance(x,Path) else x for x in cmd]],
                  input=src,capture_output=True,timeout=timeout,check=True)
 cpu1=resource.getrusage(resource.RUSAGE_CHILDREN)
 return r,time.perf_counter()-t,cpu1.ru_utime+cpu1.ru_stime-cpu0.ru_utime-cpu0.ru_stime
def split(s):
 return s&((1<<64)-1), s>>64
writer=None
for ii,v in enumerate(srcs):
 name=v['file']; src=(a.cohort/'in'/f'{name}.txt').read_bytes();assert sha(src)==v['input_sha256']
 n,d,q,weight=fields(src)
 def W(z):
  res=0
  while z:
   z0=(z&-z);res+=weight[z0.bit_length()-1];z^=z0
  return res
 outputs={}
 for k in (['base','trace'] if ii%2 else ['trace','base']):
  r,wall,cpu=run([a.tester,a.old if k=='base' else a.trace],src,2.5)
  assert wall<2.,(name,wall)
  game=replay(src,r.stdout)
  report=re.search(rb'Score = (\d+)\b',r.stderr)
  assert report and int(report[1])==game['absolute'],(name,k,r.stderr,game)
  norm=b'\n'.join(l for l in r.stdout.splitlines() if not l.startswith(b'#'))+b'\n'
  outputs[k]=(r,game,norm,wall,cpu)
  (rr/f'{name}.{k}.out').write_bytes(r.stdout)
 rc,game,norm,wall,cpu=outputs['trace']; base=outputs['base']
 original=norm==base[2]
 assert original,(name,sha(norm),sha(base[2]),game,base[1])
 tape=[];snaps=[];phase=None
 for x in rc.stdout.splitlines():
  if x.startswith(b'#snap '):
   _,s,remaining,*xx=x.decode().split();assert len(xx)==2*n and int(remaining)==q-len(tape)
   where=list(map(int,xx[:n]));expect=list(map(float,xx[n:]))
   assert set(where)==set(range(d)) and all(t>0 for t in expect)
   if s=='start':phase=len(tape);continue
   assert phase is not None
   input1=f'{n} {d} {phase} {len(tape)}\n'+' '.join(map(str,where))+'\n'+' '.join(xx[n:])+'\n'+'\n'.join(tape)+'\n'
   snaps.append((s,len(tape),where,input1.encode()))
  elif not x.startswith(b'#') and len(tape)<q:
   l,r,*i=map(int,x.split());L,R=mask(i[:l]),mask(i[l:]);assert L&R==0 and L and R
   s=(W(L)>W(R))-(W(L)<W(R));tape.append(' '.join(map(str,(*split(L),*split(R),s))))
 assert phase is not None and snaps[-1][0]=='terminal'
 for j,(s,used,where,val) in enumerate(snaps):
  (rr/f'{name}.{s}.dat').write_bytes(val)
  bags=[mask(i for i,k in enumerate(where) if k==g) for g in range(d)]
  t0=loads(where,weight,d); assert all(W(z)==p for z,p in zip(bags,t0))
  result={}
  mode_order=[0,1,2] if (ii+j)%2 else [2,1,0]
  for mode in mode_order:
   r,ti,cp=run([a.shadow,str(mode)],val,2.0)
   (rr/f'{name}.{s}.{mode}.claims').write_bytes(r.stdout)
   first,*rows=r.stdout.decode().splitlines()
   head, *m=first.split();assert head=='summary'
   k,eligible,added,one,conflict,edges,setup,scan,bmatch=map(int,m[:9]);ccpu=float(m[9])
   single,num,*select=map(int,m[10:]);assert num==len(select)
   cs=[];keys=set()
   for row in rows:
    tag,x,y,al,ah,bl,bh,fee,prx,prr,sign=row.split()
    x,y,al,ah,bl,bh,prx,prr,sign=map(int,(x,y,al,ah,bl,bh,prx,prr,sign));A=al|(ah<<64);B=bl|(bh<<64)
    assert (x,y,A,B) not in keys;keys.add((x,y,A,B))
    assert 0<=x<y<d and A&bags[x]==A and B&bags[y]==B and (A or B)
    u,vv=W(A)-W(B),W(bags[x]^A)-W(bags[y]^B)
    assert ((u>0)-(u<0))==sign==((vv>0)-(vv<0))
    assert u*vv>0 and float(fee)>0 and 0<=prx<=mode and 0<=prr<=mode
    assert t0[x]-u>0 and t0[y]+u>0
    cs.append((x,y,u,2*u*vv))
   assert eligible==len(cs) and edges==len(set((x,y) for x,y,u,g in cs))
   def check(ss):
    cut=set()
    m=t0.copy();delta=0
    for a0 in ss:
     x,y,u,g=cs[a0];assert x not in cut and y not in cut
     cut.update((x,y));m[x]-=u;m[y]+=u;delta+=g
    assert min(m)>0 and sum(x*x for x in t0)-sum(x*x for x in m)==delta
    return exact_score(m),delta
   score0=exact_score(t0)
   sm,du=check(select);sg,du1=check([single] if single>=0 else [])
   assert (num>0)==(eligible>0) and (single>=0)==(eligible>0)
   assert max(sm,sg)<=score0
   # Hindsight ceiling isolates candidate/proof scarcity from proxy selection.
   # This observer branch never selects for the shadow.
   best={}
   for x,y,u,g in cs:best[x,y]=max(best.get((x,y),0),g)
   ht=[0]*(1<<d)
   for M in range(1,1<<d):
    h=(M&-M).bit_length()-1
    ht[M]=ht[M^(1<<h)]
    for o in range(h+1,d):
     if M>>o&1 and (h,o) in best:ht[M]=max(ht[M],ht[M^(1<<h)^(1<<o)]+best[h,o])
   assert ht[-1]>=du
   result[mode]=(keys,dict(v, snapshot=s,mode=mode,proof_queries=0,prefix_real_queries=used,rank_queries=phase,
       base_wall=base[3],base_cpu=base[4],trace_wall=wall,trace_cpu=cpu,output_same=original,original_sha=sha(norm),
       absolute=score0,unmodified_final_absolute=game['absolute'],certified=eligible,added=added,considered=k,one_missing=one,conflict=conflict,edges=edges,
       selected=num,single_score=sg,multi_score=sm,single_squared_gain=du1,multi_squared_gain=du,hindsight_sq_gain=ht[-1],
       max_single_sq_gain=max((u[3] for u in cs),default=0),setup_ns=setup,scan_ns=scan,match_ns=bmatch,shadow_cpu_ns=ccpu,
       subprocess_cpu=cp,subprocess_wall=ti))
  assert result[0][0]<=result[1][0]<=result[2][0]
  for k in range(3):
   r=result[k][1]
   if writer is None:
    writer=csv.DictWriter(f,fieldnames=list(r),lineterminator='\n');writer.writeheader()
   writer.writerow(r)
 f.flush()
 if (ii+1)%5==0 or ii+1==len(srcs):print(a.cohort.name,ii+1,len(srcs),flush=True)
