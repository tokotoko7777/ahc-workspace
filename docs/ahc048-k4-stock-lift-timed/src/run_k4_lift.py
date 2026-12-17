#!/usr/bin/env python3
"""Sequential pinned four-arm actual AHC048 outputs; requires shared lock."""
import csv,hashlib,json,os,re,subprocess,sys,time
from pathlib import Path
from render_replay import replay_rgb
from replay import replay
here=Path.cwd()
out=Path(sys.argv[1]).resolve();out.mkdir()
(tools:=out/'visrun').mkdir()
(rawdir:=out/'raw').mkdir()
assert os.sched_getaffinity(0)=={6}
vis=here/'official/tools/target/release/vis'
modes=[('A','render','render_only'),('B','k4-shadow','k4_lift'),('C','k4-coarse','k4_lift'),('D','k4-adj','k4_lift')]
def sha(x):return hashlib.sha256(x).hexdigest()
def info(text,tag):
    x,=[z for z in text.splitlines() if z.startswith(tag+' ')]
    a=x.split()[1:];assert len(a)%2==0
    return dict(zip(a[::2],a[1::2],strict=True))
def meta(cohort):
    return [(cohort,z) for z in csv.DictReader((cohort/'meta.csv').open())]
groups=[meta(Path(x).resolve()) for x in sys.argv[2:]]
jobs=[]
for n in range(max(map(len,groups))):
    for g in groups:
        if n<len(g):jobs.append(g[n])
keys=None;results=[]
for serial,(group,r) in enumerate(jobs):
    path=(group/'in'/(r['file']+'.txt')).resolve()
    buf=path.read_bytes();assert r['sha256']==sha(buf)
    n,k,h,T,D=map(int,buf.splitlines()[0].split());assert n==20 and k==4 and h==1000
    run_order=modes[serial%4:]+modes[:serial%4]
    for arm,mode,binary in run_order:
        stem=f'{group.name}.{r["file"]}.{arm}'
        st=time.monotonic_ns()
        proc=subprocess.run([here/'bin'/binary,mode],input=buf,capture_output=True,check=True,timeout=4)
        elapsed=(time.monotonic_ns()-st)*1e-9
        expected=info(proc.stderr.decode(),'RUN048')
        old=int(expected['actual'])
        stats={}
        if arm!='A':
            stats=info(proc.stderr.decode(),'K4LIFT')
            assert int(stats['integer'])==old
        outp=rawdir/(stem+'.out');outp.write_bytes(proc.stdout)
        (rawdir/(stem+'.err')).write_bytes(proc.stderr)
        results.append([])
        visp=subprocess.run([vis,path,outp],cwd=tools,capture_output=True,check=True,timeout=10)
        (rawdir/(stem+'.judge')).write_bytes(visp.stdout)
        assert not visp.stderr
        match=re.fullmatch(rb'Score = (\d+)\s*',visp.stdout)
        s,c=replay_rgb(buf,proc.stdout);s2=replay(buf,proc.stdout)
        assert match and int(match[1])==s[0]==s2[0] and len(c)==h
        assert s[1]==s2[1] and s[2]==s2[2] and s[2]<=T
        chosen=int(stats.get('chosen',0));coarse=int(stats.get('coarse',-1));adj=int(stats.get('adj',-1))
        allowed=adj if arm=='D' else coarse if arm=='C' else old
        assert s[0]==min(old,allowed) and chosen==(allowed<old)
        assert not chosen or (int(stats['lift_ops'])==s[2] and int(stats['lift_pours'])==s[1])
        row=dict(case=f'{group.name}.{r["file"]}',group=group.name,index=serial,seed=r['seed'],
            T=T,D=D,arm=arm,mode=mode,wall_s=elapsed,score=s[0],pours=s[1],ops=s[2],
            waste=s[7],left=s[8],cmye=s[9],integer=old,coarse=coarse,adj=adj,chosen=chosen,
            input_sha256=r['sha256'],output_sha256=sha(proc.stdout))
        for field in ('covered','mixed','tried','accepted','prep_us','greedy_us','adj_us','emit_us','total_us','total_wall_us'):
            row[field]=int(stats.get(field,0))
        if keys is None:keys=list(row)
        results[-1]=row
        print(stem,s[0],round(elapsed,4),old,coarse,adj,chosen,flush=True)
        with (out/'scores.csv').open('w') as f:
            w=csv.DictWriter(f,fieldnames=keys);w.writeheader();w.writerows(results)
assert len(results)==4*len(jobs)
