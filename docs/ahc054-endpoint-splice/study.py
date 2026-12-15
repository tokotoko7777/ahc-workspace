#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,json,os,re,statistics,subprocess,tempfile,time
SPLIT=dict(dev=16,selection=20,held=40,stress=36)
DIAGNOSTICS="possible near pairs pair_tests simulations selected pair_len geometric_saving".split()
V="bank options decisions switches suffix_runs cumulative_plans active_turns cutoff resets".split()
D="goal_reveal spine_steps max_spine_edge unique_edges longest_run reversals".split()
C="cohort file seed N K input_sha output_sha arm turns path planted redraws actions wall_s".split()+DIAGNOSTICS+D+V
P=Path(__file__).resolve().parent
OLD_PHASES={"dev":8,"primary":20,"bare":8}
def seeds(phase):
  return [int.from_bytes(hashlib.sha256(f"AHC054/folded-culdesacs/v2/{phase}/{i}".encode()).digest()[:8],"little") for i in range(SPLIT[phase])]

def main():
 p=argparse.ArgumentParser()
 for k in ("gen","tester","replay","excluded_seeds","out"):p.add_argument(k,type=lambda s:Path(s).resolve())
 p.add_argument("phase",choices=SPLIT)
 p.add_argument("arms",nargs="+")
 p.add_argument("--work",type=lambda s:Path(s).resolve())
 a=p.parse_args()
 current={s for p in SPLIT for s in seeds(p)}
 old={int.from_bytes(hashlib.sha256(f"AHC054/public-action-20261215/v1/{p}/{i}".encode()).digest()[:8],"little") for p,l in OLD_PHASES.items() for i in range(l)}
 historical=set(map(int,a.excluded_seeds.read_text().splitlines()))
 assert len(current)==sum(SPLIT.values()) and not (current & (old|historical))
 targets=seeds(a.phase)
 work=(a.work or a.out.parent)/a.phase;work.mkdir(parents=True,exist_ok=True)
 (work/'seeds').write_text(''.join(f"{s}\n" for s in targets))
 if not (work/'in').exists():subprocess.run([a.gen,work/'seeds','-d',work/'in'],check=True)
 arms=[(k,Path(v).resolve()) for k,v in (s.split('=',1) for s in a.arms)]
 d=a.out.with_suffix('.manifest.csv')
 with a.out.open('w') as f,d.open('w') as fd,tempfile.TemporaryDirectory() as td:
  fcols=C[:6]
  w=csv.DictWriter(f,fieldnames=C,lineterminator="\n");w.writeheader()
  wm=csv.DictWriter(fd,fieldnames=fcols,lineterminator="\n");wm.writeheader()
  tmp=Path(td)/'out'
  for i,s in enumerate(targets):
   case=work/'in'/f'{i:04d}.txt'
   raw=case.read_bytes()
   n=int(raw.split(maxsplit=1)[0]);k=sum(row.count(b'T') for row in raw.splitlines()[1:n+1])
   base=dict(zip(fcols,[a.phase,f'{i:04d}',s,n,k,hashlib.sha256(raw).hexdigest()],strict=True))
   wm.writerow(base);fd.flush()
   ordered=arms[i%len(arms):]+arms[:i%len(arms)]
   if i%2:ordered.reverse()
   for key,arm in ordered:
    st=time.monotonic_ns()
    test=subprocess.run([a.tester,arm],input=raw,capture_output=True,check=True,timeout=6)
    wall=(time.monotonic_ns()-st)/1e9
    assert wall<2,(i,key,wall)
    tmp.write_bytes(test.stdout)
    q=subprocess.run([a.replay,case,tmp],env=os.environ|dict(AHC054_REPLAY_METRICS="1"),capture_output=True,check=True)
    turns,planted,path,actions,redraws=map(int,q.stdout.split())
    t=re.search(rb'^Score = (\d+)$',test.stderr,re.M)
    assert t and int(t.group(1))==turns and turns>=path>0,(i,key,test.stderr)
    trace=re.search(rb'^P (.*)$',test.stderr,re.M)
    d=q.stderr.strip().split()
    assert d[0]==b'D' and len(d)==1+len(D)
    row=base|dict(arm=key,turns=turns,planted=planted,path=path,actions=actions,redraws=redraws,
       wall_s=f'{wall:.8f}',output_sha=hashlib.sha256(test.stdout).hexdigest())|dict(zip(D,map(int,d[1:]),strict=True))
    if trace:row|=dict(zip(DIAGNOSTICS,map(int,trace.group(1).split()),strict=True))
    v=re.search(rb"^V (.*)$",test.stderr,re.M)
    if v:row|=dict(zip(V,map(int,v.group(1).split()),strict=True))
    w.writerow(row);f.flush()
   print(a.phase,i+1,key,flush=True)
if __name__=='__main__':main()
