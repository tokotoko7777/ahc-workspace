#!/usr/bin/env python3
"""Same-case audit with original metadata and integer relative scoring."""
from decimal import Decimal
from collections import Counter
import argparse,csv,hashlib,json,os,re,subprocess as sp,multiprocessing as mp
from pathlib import Path
from verify import KEYS,checked
from benchmark import sha
N=2000
TOP=('asi1024',1981252894878)
H={
 'seeds':'f63752a346a388e810574d22c9ee271f4f77d0b5f9e353084f2c335417c96482',
 'metadata':'53a2f72e96d7b9b40f3968797422cb4c7ce849a3a7eaeeae720a2fc5e0ee0fa5',
 'historical':'786a2204ffee292478e225dfed315024266eaa27b648287047a2955417cc25c9'
}
def relative(v,ma):
   return sum((2*10**9*a+b)//(2*b) if b else 0 for a,b in zip(v,ma,strict=True))

def worker(inp):
    cpu,k,rows,a=inp
    os.sched_setaffinity(0,{cpu})
    file=a.work/'checkpoint'/f'cpu{k}.csv'
    last={}
    if file.exists():last={r['file']:r for r in csv.DictReader(file.open())}
    with file.open('a',newline='') as f:
       w=csv.DictWriter(f,fieldnames=KEYS)
       if not last:w.writeheader()
       for i,z in enumerate(rows):
          if z['file'] in last:continue
          p=a.work/'in'/f"{z['file']}.txt"
          r=checked(p,z['seed'],a.tester,a.solver,None,fast=a.replay,also_python=i%23==0)
          w.writerow(r);f.flush()
          if i%48==47:print(f'CPU {cpu}: {i+1}/{len(rows)}',flush=True)
    return list(csv.DictReader(file.open()))

def main():
    q=argparse.ArgumentParser()
    for k in ('seeds','metadata','historical','ranks','gen','traced','tester','solver','source','replay','work'):
       q.add_argument(k,type=Path)
    q.add_argument('--cpus',default='0,1,2,3,4,5,6')
    q.add_argument('--freeze',required=True)
    a=q.parse_args()
    for k,v in vars(a).items():
      if isinstance(v,Path):setattr(a,k,v.resolve())
    assert sha(a.source)==a.freeze
    for k,h in H.items():assert sha(getattr(a,k))==h
    ranks=json.loads(a.ranks.read_text())
    assert [r['UserScreenName'] for r in ranks if r['Place']==1]==[TOP[0]]
    rows=list(csv.DictReader(a.metadata.open()))
    assert len(rows)==N and [r['file'] for r in rows]==[f'{i:04}' for i in range(N)]
    assert [r['seed'] for r in rows]==a.seeds.read_text().splitlines()
    a.work.mkdir(parents=True,exist_ok=True)
    (a.work/'checkpoint').mkdir(exist_ok=True)
    manifest=dict(source_sha256=a.freeze,solver_sha256=sha(a.solver),replay_sha256=sha(a.replay),tester_sha256=sha(a.tester),constraints=H,cpu_layout=a.cpus)
    idfile=a.work/'manifest.json'
    if idfile.exists():assert json.loads(idfile.read_text())==manifest
    else:idfile.write_text(json.dumps(manifest,indent=2)+'\n')
    if not (a.work/'in'/'1999.txt').is_file():
       sp.run([a.gen,a.seeds,'--dir',a.work/'in'],check=True)
    if not (a.work/'instrument.log').is_file():
       r=sp.run([a.traced,a.seeds,'--dir',a.work/'traced'],capture_output=True,check=True)
       (a.work/'instrument.log').write_bytes(r.stderr)
    meta=list(csv.reader((a.work/'instrument.log').open()));assert len(meta)==N
    digest=hashlib.sha256()
    for v,t in zip(rows,meta,strict=True):
       assert (v['seed'],Decimal(v['R']),v['num_cluster'],v['num_pond'])==(t[0],Decimal(t[1]),t[2],t[3])
       f=v['file']+'.txt';x=(a.work/'in'/f).read_bytes()
       assert x==(a.work/'traced'/f).read_bytes()
       first,*r=x.decode().splitlines()
       n,m,c=first.split()
       assert (n,m,Decimal(c))==('50','1000',Decimal(v['R']))
       assert sum(s.count('#') for s in r[:50])==int(v['num_cluster'])+int(v['num_pond'])
       digest.update(x)
    with a.historical.open(newline='') as f:
       r=csv.reader(f);assert next(r)[:2]==['max','1000000000']
       tab={user:[max(0,int(x)) for x in cols] for user,*cols in r}
    assert len(tab)==1128 and all(len(r)==N for r in tab.values())
    maximum=[max(v) for v in zip(*tab.values(),strict=True)]
    orig={k:relative(v,maximum) for k,v in tab.items()}
    assert max(orig,key=orig.get)==TOP[0] and orig[TOP[0]]==TOP[1]
    print(f'Official inputs and metadata matched {N}; archive winner {TOP}',flush=True)
    cpus=[int(c) for c in a.cpus.split(',')]
    assert not set(cpus)-os.sched_getaffinity(0)
    with mp.Pool(len(cpus)) as p:
       checked_rows=[r for acc in p.map(worker,[(cpu,k,rows[k::len(cpus)],a) for k,cpu in enumerate(cpus)]) for r in acc]
    checked_rows.sort(key=lambda r:r['file'])
    assert [r['file'] for r in checked_rows]==[r['file'] for r in rows]
    ys=[int(r['score']) for r in checked_rows]
    new=[max(x,z) for x,z in zip(maximum,ys,strict=True)]
    results={k:relative(v,new) for k,v in tab.items()}
    best=relative(ys,new)
    with (a.work/'case_results.csv').open('w',newline='') as f:
       cols=KEYS+['archived_case_max','recomputed_case_max','archived_winner_abs']
       w=csv.DictWriter(f,fieldnames=cols);w.writeheader()
       for i,r in enumerate(checked_rows):
          w.writerow(dict(r,archived_case_max=maximum[i],recomputed_case_max=new[i],archived_winner_abs=tab[TOP[0]][i]))
    o=dict(**manifest,official_count=N,archive_people=len(tab),ordered_input_sha256=digest.hexdigest(),
      old_archive_raw=111443279822,old_archive_relative=1336637386355,
      raw=sum(ys),archived_winner=TOP[0],archived_winner_relative=TOP[1],winner_same_recomputed=results[TOP[0]],
      best_recomputed_user=max(results,key=results.get),best_recomputed_score=max(results.values()),
      own_archived_basis=relative(ys,maximum),own_recomputed_basis=best,
      hypothetical_rank=sum(r>best for r in results.values())+1,hypothetical_ties=sum(r==best for r in results.values()),
      max_wall=max(float(r['wall']) for r in checked_rows),
      updated_maxima=sum(i!=j for i,j in zip(maximum,new,strict=True)),
      accepted=sum(int(r['accepted']) for r in checked_rows),
      moved=sum(int(r['moved']) for r in checked_rows),pairs=sum(int(r['paired']) for r in checked_rows),
      internal_diff=sum(int(r['internal_diff'])!=0 for r in checked_rows),
      timeout_turns=sum(int(r['timeout_turns']) for r in checked_rows))
    (a.work/'summary.json').write_text(json.dumps(o,indent=2)+'\n')
    print(json.dumps(o,indent=2),flush=True)
if __name__=='__main__':main()
