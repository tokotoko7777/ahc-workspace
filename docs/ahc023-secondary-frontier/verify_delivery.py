#!/usr/bin/env python3
"""Bind archived case manifests and measured output hashes; scoring was done by two independent programs at measurement."""
import argparse,csv,hashlib,json
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('compact',type=Path)
p.add_argument('raw',nargs='+',type=Path)
a=p.parse_args()
def sha(x):return hashlib.sha256(x.read_bytes()).hexdigest()
def check(q):
    if not (q/'SHA256SUMS').is_file():return
    expect=set()
    for line in (q/'SHA256SUMS').read_text().splitlines():
        h,n=line.split('  ',1)
        assert n not in expect
        expect.add(n)
        assert sha(q/n)==h,(q,n)
    actual={f.relative_to(q).as_posix() for f in q.rglob('*') if f.is_file() and f!=q/'SHA256SUMS'}
    assert expect==actual,(q,sorted(expect^actual))
def track():
    for q in [a.compact,*a.raw]:check(q)
    data={}
    for q in a.raw:
        for x in (q/'input').glob('*/manifest.json'):
            tag=x.parent.name
            m=json.loads(x.read_text())
            assert tag not in data and m==json.loads((a.compact/'manifests'/x.name.replace('manifest',tag)).read_text())
            data[tag]={v['file']:v for v in m}
            assert len(data[tag])==len(m)
            for row in m:assert sha(x.parent/'in'/(row['file']+'.txt'))==row['input_sha']
    suites=('fixed-shadow','fixed-arms','cert-fixed','joint-fixed','bound-fixed','dev1','dev2','dev3','dev4','dev5','seed-order','holdout','stress')
    seen=set();counts={}
    for name in suites:
        d=[x/'output'/(name+'-outputs') for x in a.raw if (x/'output'/(name+'-outputs')).is_dir()]
        csvs=[a.compact/'results'/(name+'.csv')]
        if not csvs[0].is_file():csvs=sorted((a.compact/'results').glob(name+'-[0-9][0-9].csv'))
        if not csvs:
            assert not d
            continue
        assert len(d)==1,d
        tag='fixed' if name in ('fixed-shadow','fixed-arms','cert-fixed','joint-fixed','bound-fixed') else 'trace' if name=='seed-order' else name
        count=0;outputs=set()
        for val in csvs:
            for r in csv.DictReader(val.open()):
                k=(name,r['file'],r['rep'],r['arm'])
                assert k not in seen and r['input_sha']==data[tag][r['file']]['input_sha']
                seen.add(k);count+=1
                f=f"{r['file']}.{r['arm']}.{r['rep']}.out";outputs.add(f)
                assert sha(d[0]/f)==r['output_sha'],k
        assert outputs=={x.name for x in d[0].iterdir() if x.is_file()},d
        counts[name]=count
    print(json.dumps(dict(input_cases=sum(map(len,data.values())),trials=len(seen),by_suite=counts),indent=2))
track()
