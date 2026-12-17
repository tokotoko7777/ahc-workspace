#!/usr/bin/env python3
"""Sequential/alternating official plus independent checks. Requires shared exclusion."""
import argparse,csv,hashlib,os,re,subprocess,time
from pathlib import Path
from independent import score
p=argparse.ArgumentParser()
p.add_argument('dest',type=Path);p.add_argument('cohorts',nargs='+',type=Path)
p.add_argument('--bin',default='early-condition-live');p.add_argument('--arms',default='0,1,2,3')
a=p.parse_args()
R=Path(__file__).resolve().parent.parent
a.dest.mkdir(parents=True)
arms=a.arms.split(',')
sha=lambda z:hashlib.sha256(z).hexdigest()
records=[]
with (a.dest/'live.csv').open('w') as table:
 w=None
 for c in a.cohorts:
  for i,r in enumerate(csv.DictReader((c/'manifest.csv').open())):
   key=r['file'];path=c/'in'/(key+'.txt');b=path.read_bytes();assert sha(b)==r['input_sha']
   for arm in arms if i%2==0 else arms[::-1]:
    start=time.monotonic()
    z=subprocess.run([R/'build/tester',R/'build'/a.bin],input=b,check=True,capture_output=True,
                     timeout=2.4,env=os.environ|dict(AHC045_EARLY_ARM=arm))
    wall=time.monotonic()-start
    stat=re.search(rb'^Score = (\d+)$',z.stderr,re.M)
    aud=re.search(rb'^EC045 (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)$',z.stderr,re.M)
    truth=score(b,z.stdout)
    assert stat and int(stat[1])==truth['score']>0,(c,key,arm,z.stderr[:100])
    assert wall<2,(c,key,arm,wall)
    raw=z.stdout.split(b'!\n',1)[0].splitlines()
    tag=(a.dest/(c.name+'-'+key+'-'+arm))
    tag.with_suffix('.out').write_bytes(z.stdout);tag.with_suffix('.judge').write_bytes(z.stderr)
    data=dict(zip(('aud_arm','early','particles','conditioned','complete','fit_us'),map(int,aud.groups()),strict=True)) if aud else dict(aud_arm=int(arm),early=0,particles=0,conditioned=0,complete=0,fit_us=0)
    left='\n'.join(t.decode()for t in raw[:data['early']]).encode()
    o=r|dict(cohort=c.name,arm=int(arm),wall=round(wall,8),early_sha=sha(left),raw_sha=sha(z.stdout))|truth|data
    if w is None:w=csv.DictWriter(table,fieldnames=list(o));w.writeheader()
    w.writerow(o);table.flush()
   print(c.name,key,flush=True)
