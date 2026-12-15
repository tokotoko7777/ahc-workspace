#!/usr/bin/env python3
from pathlib import Path
import argparse,csv,hashlib,json,os,re,subprocess,tempfile,time
P=Path(__file__).resolve().parent
SIZES={'dev':12,'selection':18,'holdout':24,'stress':18}
p=argparse.ArgumentParser()
for k in ('gen','vis','independent','original_seeds','work','csv'):p.add_argument(k,type=lambda s:Path(s).resolve())
p.add_argument('cohort',choices=SIZES)
p.add_argument('arms',nargs='+')
p.add_argument('--cap',type=int,default=0)
a=p.parse_args()
n=SIZES[a.cohort]
base=a.work; base.mkdir(parents=True,exist_ok=True)
prefix=f'AHC017/day-bundles-20261216/{a.cohort}/v2'
def seed(i):return int.from_bytes(hashlib.sha256(f'{prefix}/{i}'.encode()).digest()[:8],'little')
manifest=base/'manifest.json'
all_seeds=[seed(i) for i in range(288 if a.cohort=="stress" else 192)]
assert len(all_seeds)==len(set(all_seeds))
excluded=set(map(int,a.original_seeds.read_text().splitlines()))
excluded|={int(x) for x in (P/'previous-study-seeds.txt').read_text().splitlines()}
assert not (set(all_seeds)&excluded)
def choose():
    seeds=base/'seeds';seeds.write_text(''.join(f'{s}\n' for s in all_seeds))
    subprocess.run([a.gen,seeds,'-d',base/'in'],check=True,capture_output=True)
    buckets=[[] for _ in range(6)]
    for i,s in enumerate(all_seeds):
        f=base/'in'/f'{i:04d}.txt'
        data=f.read_bytes()
        v,m,d,k=map(int,data.split(b'\n',1)[0].split())
        if a.cohort=='stress' and 100*k>137*((m+d-1)//d):continue
        dense=int(10*m>=26*v)
        j=2*(0 if d<=13 else 1 if d<=22 else 2)+dense
        if len(buckets[j])>=n//6:continue
        buckets[j].append(dict(file=f.stem,seed=s,N=v,M=m,D=d,K=k,bucket=j,input_sha=hashlib.sha256(data).hexdigest()))
    selected=[x for group in buckets for x in group]
    assert len(selected)==n,[(i,len(t)) for i,t in enumerate(buckets)]
    manifest.write_text(json.dumps(selected,indent=2)+'\n')
    return selected
rows=json.loads(manifest.read_text()) if manifest.exists() else choose()
assert len(rows)==n and [r['seed'] for r in rows]==[seed(int(r['file'])) for r in rows]
arms=[(k,Path(v).resolve()) for k,v in [t.split('=',1) for t in a.arms]]
a.csv.parent.mkdir(parents=True,exist_ok=True)
cols=list(rows[0])+['arm','output_sha','score','disconnected','wall_s','score_s','diag']
with a.csv.open('w') as f,tempfile.TemporaryDirectory() as temp:
    w=csv.DictWriter(f,fieldnames=cols,lineterminator='\n');w.writeheader()
    selected=rows
    if a.cap:
        groups=[[r for r in rows if r['bucket']==q] for q in range(6)]
        assert a.cap%6==0
        selected=[r for q in groups for r in q[:a.cap//6]]
    for i,r in enumerate(selected):
        src=base/'in'/(r['file']+'.txt');raw=src.read_bytes()
        assert hashlib.sha256(raw).hexdigest()==r['input_sha']
        order=arms[i%len(arms):]+arms[:i%len(arms)]
        if i%2:order=order[::-1]
        pending=[]
        for label,binary in order:
            start=time.monotonic()
            z=subprocess.run([binary],input=raw,capture_output=True,check=True,timeout=7)
            dt=time.monotonic()-start
            assert dt<6,(label,r,dt)
            out=base/f'{r["file"]}-{label}.out';out.write_bytes(z.stdout)
            pending.append((label,out,z,dt))
        for label,out,z,dt in pending:
            start=time.monotonic()
            q=subprocess.run([a.vis,src,out],cwd=temp,text=True,check=True,capture_output=True,timeout=30)
            p0=re.fullmatch(r'Score = (\d+)\s*',q.stdout);assert p0 and int(p0[1])>0,q
            score=int(p0[1]);td=time.monotonic()-start
            q2=subprocess.run([a.independent,src,out],text=True,capture_output=True,check=True,timeout=30)
            ts,cc=map(int,q2.stdout.split());assert score==ts and cc==0,(r,label,q2,q)
            w.writerow(r|dict(arm=label,output_sha=hashlib.sha256(z.stdout).hexdigest(),score=score,disconnected=cc,
                wall_s=f'{dt:.7f}',score_s=f'{td:.7f}',diag=z.stderr.decode().strip()))
            f.flush()
        print(a.cohort,i+1,'/',a.cap or n,flush=True)
