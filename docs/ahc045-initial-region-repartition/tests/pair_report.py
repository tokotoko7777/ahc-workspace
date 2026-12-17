from collections import Counter,defaultdict
from argparse import ArgumentParser
from pathlib import Path
import csv,json,re,statistics
p=ArgumentParser();p.add_argument("paths",nargs="+",type=Path);p.add_argument("--base",default="old");a=p.parse_args()
out={}
for f in a.paths:
    A=defaultdict(dict)
    for r in csv.DictReader(f.open()):
        assert r['seed'] not in A[r['arm']]
        A[r['arm']][r['seed']]=r
    S=sorted(set.intersection(*map(set,A.values())))
    if not S:continue
    assert a.base in A
    case={}
    for p,B in A.items():
        C=A[a.base]
        rows=[(s,int(B[s]['score']),int(C[s]['score'])) for s in S]
        assert all(B[s]['input_sha']==C[s]['input_sha'] for s in S)
        D=[x-y for s,x,y in rows];T=sum(y for s,x,y in rows)
        rng=max(rows,key=lambda z:(z[1]-z[2])/z[2])
        ct=Counter('win' if d<0 else 'tie' if d==0 else 'lose' for d in D)
        stats=Counter(); panel=Counter();early=Counter(); guided=Counter()
        names={
          'IRGROUP':('warm_tried warm_accept single_tries single_accept regions exact ordered chosen via_exact via_order moved states mst_calls mst_work biggest before after gain usec',stats),
          'IRPANEL':('attempts changed rejected samples groups edges',panel),
          'IREARLY':('questions panels cities inequalities usec',early),
          'IRGUIDE':('attempts committed',guided)}
        for s in S:
            for tag,(keys,collector) in names.items():
                M=re.search(tag+r' ([^;]+)',B[s]['diag'])
                if M:collector.update(dict(zip(keys.split(),map(float,M[1].split()),strict=True)))
        case[p]=dict(n=len(S),cost=sum(x for s,x,y in rows),ref=T,delta=sum(D),pct=100*sum(D)/T,
            largest_win_removed=sum(D)-min(D),wtl={x:ct[x] for x in ('win','tie','lose')},
            worst=dict(seed=rng[0],a=rng[1],b=rng[2],pct=100*(rng[1]-rng[2])/rng[2]),
            cpu_total=sum(float(B[s]['solver_cpu']) for s in S),
            wall_max=max(float(B[s]['wall']) for s in S),questions=sum(int(B[s]['queries']) for s in S),
            question_delta=sum(int(B[s]['queries'])-int(C[s]['queries']) for s in S),
            switch_open=sum('IRSCOPE' in B[s]['diag'] and bool(re.search(r'IRSCOPE \d+ 1;',B[s]['diag'])) for s in S),
            initial=dict(stats),panel=dict(panel),early=dict(early),guided=dict(guided))
    out[f.stem]=case
print(json.dumps(out,indent=2))
