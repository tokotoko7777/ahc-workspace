#!/usr/bin/env python3
"""Frozen four-tape benchmark. Run under the external shared flock + CPU pin."""
import argparse
import csv
import hashlib
import io
import json
import statistics as st
import subprocess
from pathlib import Path

def sha(data): return hashlib.sha256(data).hexdigest()

def one(study, result, exe, meta):
    key=f"{meta['problem']}-{meta['case']}"
    p=study/f'{key}.old.tape'
    data=p.read_bytes()
    assert sha(data)==meta['tape_sha256']
    assert sha((study/f'{key}.stamp.tape').read_bytes())==meta['tape_sha256']
    reps=32 if meta['problem']==54 else 2048
    r=subprocess.run([str(exe),str(reps)],input=data,capture_output=True,check=True,timeout=13)
    (result/f'{key}.csv').write_bytes(r.stdout)
    first, rest=r.stdout.decode().split('\n',1)
    tag,kind,q,graphs,n,labels,visits,scans,h=first.split()
    assert tag=='#' and kind==('D' if meta['problem']==54 else 'R')
    assert (f'queries={q} repetitions=1 reached={visits} adjacency_scans={scans} result={h}'
            == meta['exact_labels'])
    rows=list(csv.DictReader(io.StringIO(rest)))
    assert len(rows)==36 and len({r['hash'] for r in rows})==1
    summary={}
    for consumer in ['probe','copy']:
        price={}; ratios={}
        for arm in ['fresh','reset','stamp']:
            group=[r for r in rows if r['consumer']==consumer and r['arm']==arm]
            assert sorted(int(r['position']) for r in group)==[0,0,1,1,2,2]
            assert sorted(int(r['round']) for r in group)==list(range(6))
            measurements={}
            for timing in ['cpu_ns','wall_ns']:
                ns=[int(r[timing])/(int(r['reps'])*int(q)) for r in group]
                assert min(ns)>0 and all(int(r['reps'])==reps for r in group)
                measurements[timing]=[min(ns),st.median(ns),max(ns)]
            price[arm]=measurements
        for timer in ['cpu_ns','wall_ns']:
            use={arm:{int(r['round']):int(r[timer]) for r in rows
                      if r['arm']==arm and r['consumer']==consumer} for arm in price}
            ratios[timer]={arm:st.median(use['stamp'][i]/use[arm][i] for i in range(6))
                           for arm in ['fresh','reset']}
        summary[consumer]=dict(ns_per_query=price,paired_stamp_over=ratios)
    return dict(case=key,tape_sha256=meta['tape_sha256'],raw_csv_sha256=sha(r.stdout),
                kind=kind,queries=int(q),graphs=int(graphs),capacity=int(n),labels=int(labels),
                visits=int(visits),adjacency_scans=int(scans),result=h,reps=reps,measurements=summary)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('study',type=Path);ap.add_argument('exe',type=Path);ap.add_argument('output',type=Path)
    a=ap.parse_args()
    expected=(a.study/'summary.json').read_bytes()
    assert sha(expected)=='0931c1d4f3f4452bd5ada5577939281330be10fdd919fc8a85556291547e14d2'
    exe=a.exe.resolve()
    a.output.mkdir(parents=True,exist_ok=False)
    cases=[]
    for meta in json.loads(expected):
        cases.append(one(a.study,a.output,exe,meta))
        print(json.dumps(cases[-1],ensure_ascii=False),flush=True)
    result=dict(input_manifest_sha256=sha(expected),binary_sha256=sha(exe.read_bytes()),cases=cases)
    (a.output/'summary.json').write_text(json.dumps(result,indent=2)+'\n')

if __name__=='__main__':main()
