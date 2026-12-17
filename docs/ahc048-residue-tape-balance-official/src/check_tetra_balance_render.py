#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,json,subprocess,math,re,sys
from render_replay import replay_rgb
from replay import replay
ledger=Path(sys.argv[1]).resolve();out=Path(sys.argv[2]).resolve()
cohorts={Path(c).name:Path(c).resolve() for c in sys.argv[3:]}
def read(path):return list(csv.DictReader(path.open(),delimiter='\t'))
def sh(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def run(cmd,raw=None,wd=None):
    return subprocess.run(cmd,input=raw,cwd=wd,capture_output=True,check=True,timeout=15)
runtree=Path.cwd()
bench=runtree/'bin/tetra_balance_render';vis=runtree/'official/tools/target/release/vis'
out.mkdir();wd=(out/'visrun');wd.mkdir()
expected={x['case']:x for x in read(ledger/'verified.tsv') if x['arm']=='adj'}
bases={x['case']:x for x in read(ledger/'base.tsv')}
plans={x['case']:x for x in read(ledger/'plans.tsv') if x['arm']=='adj'}
assert len(expected)==len(bases)==len(plans)==9
records=[]
for case in expected:
    cohort,number=case.split('.')
    f=(cohorts[cohort]/'in'/f'{number}.txt');raw=f.read_bytes()
    rows=raw.splitlines()
    n,k,h,T,D=map(int,rows[0].split())
    tubes=[list(map(float,t.split())) for t in rows[1:k+1]]
    req=[list(map(float,t.split())) for t in rows[k+1:]]
    rec=[]
    assert sh(f)==bases[case]['sha256']
    for mode in ('base','adj'):
        mid=mode=='base';p=ledger/'raw'/f'{case}.{"base" if mid else "adj.verify"}.tsv'
        assert sh(p)==plans[case]['base_sha256' if mid else 'plan_sha256']
        r=run([bench,mode,p],raw)
        outp=out/f'{case}.{mode}.out'
        outp.write_bytes(r.stdout)
        (out/f'{case}.{mode}.err').write_bytes(r.stderr)
        v=run([vis,f,outp],wd=wd)
        (out/f'{case}.{mode}.judge').write_bytes(v.stdout)
        assert not v.stderr
        q=re.fullmatch(rb'Score = (\d+)\s*',v.stdout)
        a,ds=replay_rgb(raw,r.stdout);b=replay(raw,r.stdout)
        assert q and int(q[1])==a[0]==b[0]
        e=expected[case]
        assert a[0]==int(e['base_cost' if mid else 'final_cost'])
        assert a[1]==b[1]==int(e['pours']) and a[2]==b[2]==int(e['ops'])<=T
        assert a[6]==b[6]==0 and abs(a[7])<1e-7 and abs(b[7])<1e-7 and abs(a[8]-b[8])<1e-7
        assert len(ds)==h and abs(a[9]-float(e['base_cmye' if mid else 'final_cmye']))<1e-8
        max_diff=0.;max_outside_error=0.
        for i,(l,obs,targ) in enumerate(zip(read(p),ds,req,strict=True)):
            assert int(l['i'])==i
            w=[int(l[f'w{z}'])*(5 if mid else 1) for z in range(k)]
            u=tubes[int(l['pure'])] if l['type']!='0' else [sum(x*t[y] for x,t in zip(w,tubes))/95 for y in range(3)]
            max_diff=max(max_diff,max(abs(x-y) for x,y in zip(u,obs)))
            max_outside_error=max(max_outside_error, abs(math.dist(u,targ)-math.dist(obs,targ)))
        assert max_diff<1e-10
        rec.append(dict(case=case,cohort=cohort,mode=mode,seed=bases[case]['seed'],K=k,T=T,D=D,served=h,
             score=a[0],pours=a[1],ops=a[2],wall_flips=sum(z.startswith(b'4 ') for z in r.stdout.splitlines()[2*n-1:]),
             material=D*(a[1]-h),left_g=a[8],abs_cmy_error=a[9],maxCmyDiff=max_diff,maxTargetDiff=max_outside_error,input_sha256=sh(f),ledger_sha256=sh(p),output_sha256=sh(outp)))
    assert rec[0]['score']>rec[1]['score']
    for k in ('ops','pours','wall_flips','material','T','D','served'):assert rec[0][k]==rec[1][k]
    assert abs(rec[0]['left_g']-rec[1]['left_g'])<1e-7
    assert (out/f'{case}.base.out').read_bytes().splitlines()[:39]==(out/f'{case}.adj.out').read_bytes().splitlines()[:39]
    records.extend(rec)
    print(case,rec[0]['score'],rec[1]['score'],flush=True)
with (out/'scores.csv').open('w') as f:
    w=csv.DictWriter(f,records[0].keys());w.writeheader();w.writerows(records)
summary=dict(checks=len(records),official_score_base=sum(x['score'] for x in records if x['mode']=='base'),
    official_score_adj=sum(x['score'] for x in records if x['mode']=='adj'),wins=9,ties=0,losses=0,max_worse=0,
    max_component_diff=max(x['maxCmyDiff'] for x in records),max_target_error_diff=max(x['maxTargetDiff'] for x in records),
    all_material_and_ops_unchanged=True,max_improve=max(records[j]['score']-records[j+1]['score'] for j in range(0,len(records),2)))
(out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps(summary,indent=2))
