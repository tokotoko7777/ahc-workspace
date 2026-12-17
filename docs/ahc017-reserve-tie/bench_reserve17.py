#!/usr/bin/env python3
"""AHC017 fresh six, fixed construction comparison and independent all-pairs audit."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import subprocess

def sha(b):return hashlib.sha256(b).hexdigest()

def take_seeds(files):
    seen=set()
    for file in files:
        for line in file.read_text().splitlines():
            h=line.strip()
            if h.isdigit():seen.add(int(h))
    assert seen, 'Provide known borrowed/development/formal seed exclusions (metadata only).'
    result=[]
    i=0
    while len(result)<6:
        seed=int.from_bytes(hashlib.sha256(f'AHC017/reserve-tie/20261217/normal/v1/{i}'.encode()).digest()[:8],'little')
        i+=1
        if seed in seen:continue
        seen.add(seed);result.append(seed)
    return result

def gen(work,tool,exclude):
    wanted=take_seeds(exclude)
    spath=work/'seeds.txt'
    spath.write_text(''.join(f'{x}\n' for x in wanted))
    target=work/'in'
    target.mkdir(exist_ok=True)
    subprocess.run([str(tool),str(spath),'--dir',str(target)],check=True)
    rows=[]
    for i,s in enumerate(wanted):
        h=f'{i:04d}'
        inp=target/(h+'.txt')
        b=inp.read_bytes()
        n,m,d,k=map(int,b.splitlines()[0].split())
        rows.append(dict(case=h,seed=s,n=n,m=m,d=d,k=k,input=str(inp.relative_to(work)),sha=sha(b)))
    with (work/'manifest.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n')
        w.writeheader();w.writerows(rows)
    return rows

def verify(work,j,inp,probe,official,independent):
    case=j['case'];pref=work/'out'/case
    raw=subprocess.run([str(probe),str(pref)],input=inp.read_bytes(),check=True,capture_output=True)
    st=json.loads(raw.stdout)
    assert st['N']==int(j['n']) and st['M']==int(j['m']) and st['D']==int(j['d']) and st['K']==int(j['k'])
    assert sha(inp.read_bytes())==j['sha']
    scores={}
    memo={}
    def comment(arm):
        out=Path(str(pref)+'.'+arm+'.out')
        if not out.exists():return
        b=out.read_bytes();bs=sha(b)
        if bs not in memo:
            p=subprocess.run([str(official),str(inp),str(out)],cwd=work,check=True,capture_output=True,text=True)
            assert not p.stderr, p.stderr
            a=re.fullmatch(r'Score = (\d+)\s*',p.stdout)
            q=subprocess.run([str(independent),str(inp),str(out)],cwd=work,check=True,capture_output=True,text=True)
            b=q.stdout.split()
            assert a and len(b)==2 and int(b[1])==0 and int(a[1])==int(b[0]),(p,q)
            memo[bs]=int(a[1])
        scores[arm]=dict(score=memo[bs],sha256=bs,days_connected=True)
    for a in ['early','equal','last','reserve']:comment(a)
    assert st['legacy_ok']==('early' in scores)
    assert bool(st['complete'])==all(k in scores for k in ['equal','last','reserve'])
    st['checks']=scores;st['unique_outputs']=len(memo);st['input']=j
    (work/(case+'.json')).write_text(json.dumps(st,indent=2)+'\n')
    print(json.dumps(st),flush=True)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('work',type=Path)
    p.add_argument('--gen',type=Path)
    p.add_argument('--vis',type=Path)
    p.add_argument('--score',type=Path)
    p.add_argument('--probe',type=Path)
    p.add_argument('--exclude',type=Path,nargs='*')
    p.add_argument('--prepare-only',action='store_true')
    p.add_argument('--cases',nargs='*')
    a=p.parse_args()
    work=a.work.resolve();work.mkdir(parents=True,exist_ok=True)
    if not (work/'manifest.csv').exists():
        if a.gen is None or not a.exclude:p.error('First use requires --gen and --exclude')
        gen(work,a.gen.resolve(),a.exclude)
    if a.prepare_only:return
    if a.vis is None or a.score is None or a.probe is None:p.error('Check requires --vis, --score, --probe')
    (work/'out').mkdir(exist_ok=True)
    rows=list(csv.DictReader((work/'manifest.csv').open()))
    for j in rows:
        if a.cases is not None and j['case'] not in a.cases:continue
        verify(work,j,work/j['input'],a.probe.resolve(),a.vis.resolve(),a.score.resolve())

if __name__=='__main__':main()
