"""Compare 1.7-second repeat profiles; no solver or inputs are opened."""
import csv
import hashlib
import json
import statistics
from collections import defaultdict
from pathlib import Path

def compute(path):
    rows=list(csv.DictReader(path.open()))
    by_case=defaultdict(dict)
    for r in rows:
        key=(int(r['rep']),int(r['role']))
        assert key not in by_case[r['file']]
        by_case[r['file']][key]=r
    assert len(by_case)==8
    for value in by_case.values():assert set(value)=={(0,0),(0,1),(1,0),(1,1)}
    rep={}
    for case,o in sorted(by_case.items()):
        score=lambda rep,n:int(o[(rep,n)]['score'])
        rep[case]=dict(d=int(o[(0,0)]['d']),base_AA=score(1,0)-score(0,0),
                       simd_AA=score(1,1)-score(0,1),
                       simd_minus_base_round0=score(0,1)-score(0,0),
                       simd_minus_base_round1=score(1,1)-score(1,0),
                       base_bytes_same=o[(0,0)]['out_sha256']==o[(1,0)]['out_sha256'],
                       simd_bytes_same=o[(0,1)]['out_sha256']==o[(1,1)]['out_sha256'])
    def spread(kind):
        values=[x[kind+'_AA'] for x in rep.values()]
        return dict(absolute_sum=sum(map(abs,values)),absolute_median=statistics.median(map(abs,values)),
                    largest_absolute=max(map(abs,values)),signed_sum=sum(values),
                    identical_output_count=sum(r[kind+'_bytes_same'] for r in rep.values()))
    initial=sum(int(x['score']) for x in rows if x['role']=='0')
    candidate=sum(int(x['score']) for x in rows if x['role']=='1')
    assert candidate-initial==sum(x['simd_minus_base_round0']+x['simd_minus_base_round1'] for x in rep.values())
    return dict(base_aa=spread('base'),simd_aa=spread('simd'),case_rows=rep,paired_score_change=candidate-initial,
                round0_change=sum(x['simd_minus_base_round0'] for x in rep.values()),
                round1_change=sum(x['simd_minus_base_round1'] for x in rep.values()),
                input_csv_sha=hashlib.sha256(path.read_bytes()).hexdigest(),scope='same binary and seed, 1.7 seconds, different timing trajectories; not a confidence interval')
if __name__=='__main__':
    path=Path(__file__).with_name('equal_cases.csv')
    print(json.dumps(compute(path),indent=2,sort_keys=True))
