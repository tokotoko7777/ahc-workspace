#!/usr/bin/env python3
import collections,csv,gzip,math,statistics,json
from pathlib import Path
P=Path('runs/frontier-probe-fixed')
files=sorted(P.glob('*.csv.gz'))
assert len(files)==24
D=collections.defaultdict(lambda:collections.defaultdict(lambda:[[],[]])); code=set()
for p in files:
    with gzip.open(p,'rt')as f:
        for r in csv.DictReader(f):
            k=r['source'],r['file'],int(r['t']),int(r['M']),int(r['U'])
            j=int(r['rank']),int(r['action']),int(r['kind']),int(r['owner']),int(r['V']),int(r['owner_score']),int(r['leader_score'])
            v=D[k][j][int(r['arm'])]
            assert len(v)==int(r['rep'])
            assert j[-2]>=0
            v.append((float(r['y9']),float(r['y19'])))
            code.add(r['runner_sha'])
assert len(code)==1
assert len(D)==135
out={}
for h,z in enumerate([9,19]):
    counts=collections.Counter(); good=[];all_pairs=[]
    for k,A in sorted(D.items()):
        m={a:statistics.mean(f[h] for f in t[0]) for a,t in A.items()}
        b=max((a for a in m if a[0]<8),key=m.get)
        d=max((a for a in m if a[0]>=8),key=m.get)
        B=[]
        for arm in range(2):
            x,y=A[d][arm],A[b][arm];assert len(x)==len(y)==32
            delta=[q[h]-p[h] for p,q in zip(y,x)]
            B.append([statistics.mean(delta),statistics.stdev(delta)/math.sqrt(len(delta))])
        pred=all(mu>150 and mu>1.8*se for mu,se in B)
        counts[k[0]+'_positions']+=1;counts['passed']+=pred
        counts['A_mean_over_150']+=B[0][0]>150
        counts['B_mean_over_150']+=B[1][0]>150
        row=dict(input=k,old_rank_action_kind_owner_V_ownerS_leaderS=b,candidate_rank_action_kind_owner_V_ownerS_leaderS=d,
                 mean_se_Banks=B,passed=pred)
        all_pairs.append(row)
        if pred:
            good.append(row);counts[k[0]+'_passes']+=1;counts['turn_'+str(k[2])+'_passes']+=1;counts['kind_'+str(d[2])+'_passes']+=1
            counts['old_and_new_same_kind']+=b[2]==d[2]
    out[z]={'counts':dict(counts),'good':good,'all_pairs':all_pairs}
print(json.dumps({'codehash':code.pop(),'inputs':24,'positions':len(D),'results':out},indent=2))
