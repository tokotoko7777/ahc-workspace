#!/usr/bin/env python3
"""Legal fixed-work, not wall-clock evidence. Does not use historical inputs."""
from pathlib import Path
import csv,hashlib,subprocess,json,re,sys
from replay import replay
from replay_bits import replay_bits
from statistics import mean

def sh(b): return hashlib.sha256(b).hexdigest()
b=Path(sys.argv[1]).resolve();d=Path(sys.argv[2]).resolve()
src=Path('run/k5-dual-fixed-src/k5_dual_fixed.cpp')
bin=Path('bin/k5_dual_fixed').resolve()
vis=Path('official/tools/target/release/vis').resolve()
assert sh(vis.read_bytes())=='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
rows=list(csv.DictReader((b/'meta.csv').open()));assert len(rows)==3
d.mkdir(exist_ok=False)
toy=subprocess.run([bin,'toy'],check=True,capture_output=True).stdout
(d/'toy.log').write_bytes(toy)
assert toy.splitlines()[-1]==b'toy_checks\t120'
record=[]
for r in rows:
    f=b/'in'/(r['file']+'.txt');inp=f.read_bytes();h=sh(inp)
    assert h==r['sha256'] and int(r['K'])==5 and int(r['T'])==16000
    for q in (19,38):
        for mode in (0,1,2):
            key=f"{r['file']}-q{q}-m{mode}"
            out=d/(key+'.out')
            p=subprocess.run([bin,str(q),str(mode),str(32 if mode==0 else 0)],input=inp,capture_output=True,check=True,timeout=12)
            out.write_bytes(p.stdout);j=json.loads(p.stderr);(d/(key+'.err')).write_bytes(p.stderr)
            v=subprocess.run([vis,f,out],cwd=d,capture_output=True,check=True,timeout=12)
            (d/(key+'.judge')).write_bytes(v.stdout)
            sc=int(re.fullmatch(rb'Score = (\d+)\s*',v.stdout)[1])
            a,c=replay(inp,p.stdout),replay_bits(inp,p.stdout)
            assert a[:3]==c[:3]==(sc,j['pours'],j['ops'])
            assert j['score']==sc and j['q']==q and j['mode']==mode and j['allocated_lane_cells']==10*q
            assert abs(a[-1]-j['error'])<1e-6 and abs(c[-1]-j['error'])<1e-6
            assert abs(a[-2]-j['unused_stock_units']/q)<1e-7 and abs(c[-2]-j['unused_stock_units']/q)<1e-7
            assert a[6]==c[6]==0 and abs(a[7])<1e-7 and abs(c[7])<1e-7
            assert int(r['T'])>=j['ops'] and 1000<=j['pours']<=1004
            if mode==2:
                assert j['active_lanes']==10 and j['wraps']>0
                assert j['pours']==1001 and j['unused_stock_units']==q # last request shifts one unit of stock
            rec={'case':r['file'],'seed':r['seed'],'input_sha':h,'T':int(r['T']),'D':int(r['D']),**j,
                 'official':sc,'independent_bfs':a[0],'independent_bits':c[0],
                 'out_sha':sh(p.stdout),'stderr_sha':sh(p.stderr),'judge_sha':sh(v.stdout)}
            record.append(rec)
            print(key,'score',sc,'error',j['error'],'ops',j['ops'],'pours',j['pours'],'wraps',j['wraps'],flush=True)
def savecsv(f,x):
    with f.open('w') as s:
        w=csv.DictWriter(s,x[0].keys());w.writeheader();w.writerows(x)
savecsv(d/'scores.csv',record)
delta=[]
for q in (19,38):
    for j in rows:
        case=j['file']
        a,c=[x for x in record if x['q']==q and x['case']==case and x['mode']<2]
        delta.append(dict(case=case,q=q,four=a['score'],five=c['score'],error4=a['error'],error5=c['error'],
                          strict_five=c['strict_five'],changed_five=c['changed_five'],ops4=a['ops'],ops5=c['ops'],
                          pours4=a['pours'],pours5=c['pours']))
savecsv(d/'support-delta.csv',delta)
summary=dict(cases=3,certified_outputs=len(record),oracle_requests=sum(r['oracle_requests'] for r in record),
             no_submit=True,no_formal_cases=True,timed_gate=False,
             k5_path_counts={'q19':10,'q38':10,'q39_upper_by_area':9},k6_geometry_only={'q19':12},
             max_ops=max(r['ops'] for r in record),max_wrapping=max(r['wraps'] for r in record),
             solver_src_sha=sh(src.read_bytes()),helpers_sha=sh((src.parent/'k4_helpers.inc').read_bytes()))
(d/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps(summary,indent=2))
