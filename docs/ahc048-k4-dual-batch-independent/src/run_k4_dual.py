#!/usr/bin/env python3
import csv,hashlib,os,re,subprocess,sys,time
from pathlib import Path
from render_replay import replay_rgb
from replay import replay
here=Path.cwd();dst=Path(sys.argv[1]).resolve();dst.mkdir()
(raw:=dst/'raw').mkdir();(wd:=dst/'visrun').mkdir()
assert os.sched_getaffinity(0)=={6}
vis=here/'official/tools/target/release/vis'
modes=[('A','render','render_only'),('B','dual-shadow','k4_dual'),('C','dual19','k4_dual'),('D','dual-portfolio','k4_dual')]
def sh(x):return hashlib.sha256(x).hexdigest()
def info(text,tag):
    x,=[l for l in text.splitlines() if l.startswith(tag+' ')]
    a=x.split()[1:]
    return dict(zip(a[::2],a[1::2],strict=True))
groups=[[(p,r) for r in csv.DictReader((p/'meta.csv').open())] for p in map(Path,sys.argv[2:])]
jobs=[g[n] for n in range(max(map(len,groups))) for g in groups if n<len(g)]
rows=[]
for i,(g,r) in enumerate(jobs):
    p=(g/'in'/f"{r['file']}.txt").resolve()
    inp=p.read_bytes();assert sh(inp)==r['sha256']
    N,K,H,T,D=map(int,inp.splitlines()[0].split());assert N==20 and H==1000
    eligible=(K==4 and T>=12004)
    for a,m,bin in modes[i%4:]+modes[:i%4]:
        case=g.name+'.'+r['file'];stem=case+'.'+a
        t0=time.monotonic_ns()
        sol=subprocess.run([here/'bin'/bin,m],input=inp,capture_output=True,check=True,timeout=4)
        elapsed=(time.monotonic_ns()-t0)/1e9
        output=raw/f'{stem}.out';output.write_bytes(sol.stdout);(raw/f'{stem}.err').write_bytes(sol.stderr)
        score=subprocess.run([vis,p,output],cwd=wd,capture_output=True,check=True,timeout=10)
        (raw/f'{stem}.judge').write_bytes(score.stdout);assert not score.stderr
        mag=int(re.fullmatch(rb'Score = (\d+)\s*',score.stdout)[1])
        s,dis=replay_rgb(inp,sol.stdout);s2=replay(inp,sol.stdout)
        assert s[0]==s2[0]==mag and len(dis)==H and s[1]==s2[1] and s[2]==s2[2] and s[2]<=T
        trace=sol.stderr.decode()
        prep=info(trace,'RUN048')
        old=int(prep['actual'])
        v=info(trace,'K4DUAL') if a!='A' else {}
        if a!='A':
            assert int(v['applicable'])==eligible and int(v['old'])==old
        u19=int(v.get('q19',2**63-1));u38=int(v.get('q38',2**63-1))
        chosen=int(v.get('chosen',0))
        want=min(old,u19) if a=='C' else min(old,u19,u38) if a=='D' else old
        assert want==mag
        if choose:=((a=='C' and u19<old) or (a=='D' and min(u19,u38)<old)):
            assert chosen==(38 if a=='D' and u38<u19 else 19)
            assert int(v['selected_walls'])+H+int(v['selected_pours'])==s[2]
            assert int(v['selected_pours'])==s[1] and s[6]==0 and abs(s[7])<1e-6
        else:assert chosen==0
        if not eligible and a!='A':
            assert u19==u38==2**63-1 and int(v['build_us'])==int(v['q19_done'])==int(v['q38_done'])==0
        rows.append(dict(case=case,group=g.name,seed=r['seed'],K=K,T=T,D=D,applicable=int(eligible),arm=a,
            score=mag,integer=old,q19=u19,q38=u38,chosen=chosen,wall_s=elapsed,pours=s[1],ops=s[2],
            waste=s[7],left=s[8],error=s[9],input_sha=sh(inp),output_sha=sh(sol.stdout),
            **{k:int(v.get(k,0)) for k in ('q19_done','q38_done','q19_us','q38_us','build_us','selected_walls','selected_wraps','selected_pours','total_wall_us')}))
        with (dst/'scores.csv').open('w') as f:
            c=csv.DictWriter(f,rows[0].keys());c.writeheader();c.writerows(rows)
        print(stem,mag,round(elapsed,4),old,chosen,flush=True)
assert len(rows)==len(jobs)*4
