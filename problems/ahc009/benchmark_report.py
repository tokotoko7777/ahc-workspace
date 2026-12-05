#!/usr/bin/env python3
"""Report equal-budget paired scores or export exact snapshots from a benchmark ledger."""
from pathlib import Path
import argparse, hashlib, json

def rows(root, arms):
    manifest=json.loads((root/'manifest.json').read_text())
    cases=sorted((n.removesuffix('.txt'),h) for n,h in manifest['inputs'].items())
    for n,h in cases:
        row=[json.loads((root/f'{n}-{arm}.json').read_text()) for arm in arms]
        yield n,h,row

def totals(root, cand, ref):
    r=list(rows(root,(cand,ref)))
    d=sorted(a['score']-b['score'] for n,h,(a,b) in r)
    return dict(cases=len(r),candidate=sum(a['score'] for n,h,(a,b) in r),
        reference=sum(b['score'] for n,h,(a,b) in r),delta=sum(d),
        wins=sum(x>0 for x in d),losses=sum(x<0 for x in d),ties=d.count(0),
        excluding_top2=sum(d[:-2]),worst=d[0],best=d[-1],
        max_wall=max(a['wall'] for n,h,(a,b) in r))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('suite',type=Path)
    p.add_argument('--archive',choices=('baseline','sweep','diversity'))
    p.add_argument('--paired',action='store_true')
    p.add_argument('--candidate',default='sweep')
    p.add_argument('--reference',default='baseline')
    a=p.parse_args()
    if a.archive:
        print('case\tinput_sha256\tactions_sha256\tscore\tactions')
        for n,h,(z,) in rows(a.suite,(a.archive,)):
            print(n,h,hashlib.sha256(z['actions'].encode()).hexdigest(),z['score'],z['actions'],sep='\t')
    elif a.paired:
        arms=tuple(json.loads((a.suite/'manifest.json').read_text())['solvers'])
        print('case', 'input_sha256',
              *(f'{a}_{b}' for a in arms for b in ('score','wall','actions_sha256')), sep='\t')
        for n,h,r in rows(a.suite,arms):
            print(n,h,*(z for arm in r for z in (arm['score'],arm['wall'],
                  hashlib.sha256(arm['actions'].encode()).hexdigest())),sep='\t')
    else:
        print(json.dumps(totals(a.suite,a.candidate,a.reference),indent=2))

if __name__=='__main__': main()
