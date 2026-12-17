#!/usr/bin/env python3
"""Same protected solver/candidate. Fresh, separate two-part verification."""
import csv,hashlib,os,re,time,resource,subprocess,sys
from pathlib import Path
from replay import replay
from render_replay import replay_rgb
here=Path.cwd()
out=Path(sys.argv[1]).resolve();out.mkdir()
(raw:=out/'raw').mkdir();(wd:=out/'visrun').mkdir()
assert os.sched_getaffinity(0)=={6}
vis=here/'official/tools/target/release/vis'
SCORE_MAX=2**63-1
def sh(b):return hashlib.sha256(b).hexdigest()
def parse(s,tag):
    line,=[l for l in s.splitlines() if l.startswith(tag+' ')]
    k=line.split()[1:]
    return dict(zip(k[::2],k[1::2],strict=True))
def cpu():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime
def read(p):return list(csv.DictReader(p.open()))
dirs=list(map(Path,sys.argv[2:]));assert len(dirs)==7
groups=[read(d/'meta.csv') for d in dirs]
assert [len(g) for g in groups]==[24,8,8,4,4,4,4]
positive_orders=('ABD','DBA','BAD','DAB','ADB','BDA')
negative_orders=(('A1','D1','A2','D2'),('D2','A2','D1','A1'),('D1','A1','D2','A2'),('A2','D2','A1','D1'))
assert len(set(positive_orders))==6
assert sorted(x[0] for x in negative_orders)==['A1','A2','D1','D2']
table=[]
def emit(x):
    table.append(x)
    print(x['case'],x['trial'],x['mode'],x['score'],round(x['wall_s'],4),x['chosen'],flush=True)
    with (out/'scores.csv').open('w') as f:
        w=csv.DictWriter(f,table[0].keys());w.writeheader();w.writerows(table)
for t in ('positive','negative','fixed'):
    for i in range(max(map(len,groups))):
        for g,(d,group) in enumerate(zip(dirs,groups,strict=True)):
            if i>=len(group) or ((t=='positive')!=(g<3)):continue
            meta=group[i];file=(d/'in'/f"{meta['file']}.txt").resolve();buf=file.read_bytes()
            assert sh(buf)==meta['sha256']
            N,K,H,T,D=map(int,buf.splitlines()[0].split());assert N==20 and H==1000
            yes=K==4 and T>=12004
            assert yes==(t=='positive')
            if t=='positive':
                order=list(positive_orders[i%6]);work=0
            elif t=='negative':
                order=negative_orders[i];work=0
            else:
                order=('FA','FD') if i%2==0 else ('FD','FA');work=30
            for p,label in enumerate(order):
                a=label[1] if label.startswith('F') else label[0]
                mode={'A':'render','B':'dual-shadow','D':'dual-portfolio'}[a]
                binary=here/'bin'/('render_only' if a=='A' else 'k4_dual')
                name=f"{d.name}.{meta['file']}"
                stem=f'{name}.{t}.{label}'
                s0=time.monotonic_ns();c0=cpu()
                ss=subprocess.run([binary,mode,str(work)],input=buf,capture_output=True,check=True,timeout=6)
                elapsed=(time.monotonic_ns()-s0)/1e9;used=cpu()-c0
                outp=raw/f'{stem}.out';outp.write_bytes(ss.stdout);(raw/f'{stem}.err').write_bytes(ss.stderr)
                check=subprocess.run([vis,file,outp],cwd=wd,capture_output=True,check=True,timeout=10)
                (raw/f'{stem}.judge').write_bytes(check.stdout);assert not check.stderr
                result=int(re.fullmatch(rb'Score = (\d+)\s*',check.stdout)[1])
                c,v=replay_rgb(buf,ss.stdout);other=replay(buf,ss.stdout)
                assert c[:3]==other[:3] and c[0]==result and c[2]<=T and len(v)==H
                err=ss.stderr.decode()
                old=int(parse(err,'RUN048')['actual'])
                workargs=parse(err,'TRACE048');assert int(workargs['fixed'])==work
                v=parse(err,'K4DUAL') if a!='A' else {}
                if a!='A':assert int(v['applicable'])==yes and int(v['old'])==old
                coarse=int(v.get('q19',SCORE_MAX));fine=int(v.get('q38',SCORE_MAX));chosen=int(v.get('chosen',0))
                assert result== (min(old,coarse,fine) if a=='D' else old)
                assert chosen==(0 if result==old else 38 if fine<coarse else 19)
                if not yes:
                    assert coarse==fine==SCORE_MAX and chosen==0 and int(v.get('build_us',0))==0 and int(v.get('q19_done',0))==int(v.get('q38_done',0))==0
                elif chosen:
                    assert c[1]==int(v['selected_pours']) and c[2]==int(v['selected_walls'])+H+c[1]
                    assert c[6]==0 and abs(c[7])<1e-7
                emit(dict(case=name,group=d.name,trial=t,mode=label,position=p,index=i,work=work,seed=meta['seed'],
                     K=K,T=T,D=D,eligible=int(yes),wall_s=elapsed,cpu_s=used,score=result,
                     integer=old,chosen=chosen,q19=coarse,q38=fine,ops=c[2],pours=c[1],error=c[9],
                     in_sha=sh(buf),out_sha=sh(ss.stdout),done=int(workargs['completed']),integer_hash=workargs['integer_hash'],
                     candidate_hash=workargs['candidate_hash'],stop=workargs['stop'],
                     **{key:int(v.get(key,0)) for key in ('build_us','q19_done','q38_done','q19_us','q38_us','selected_wraps')}))
assert len(table)==40*3+16*4+16*2
