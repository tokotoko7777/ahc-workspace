from pathlib import Path
import csv,json,statistics as st,sys
from collections import defaultdict
root=Path(sys.argv[1])
arms=('outside','off','on')
def get(pats,key=''):
    g=defaultdict(dict)
    paths=sorted(q for pat in pats for q in root.glob(pat+'/cases.csv'))
    for p in paths:
        for r in csv.DictReader(p.open()):
            k=(p.parent.name,r['file'],int(r['rep'])) if key else (p.parent.name,r['file'])
            assert r['arm'] not in g[k];g[k][r['arm']]=r
    return g
g=get(('share-fixed-*',));g2=get(('share-recheck-*',),'rep')
assert len(g)==36 and len(g2)==3
def calculate(rows):
    work=0;merged=connected=0;raw=defaultdict(lambda:defaultdict(list));faults=[]
    for k,group in rows:
        assert set(group)==set(arms)
        assert len({r['score'] for a,r in group.items()})==1
        assert len({r['moves'] for a,r in group.items()})==1
        x=group['on']['diag'].split(';')[1].split()
        calls,hit,conn,stored=map(int,x)
        y=list(map(int,group['off']['diag'].split(';')[1].split()))
        board=group['on']['file']
        work+=calls;merged+=hit;connected+=conn
        bad={a:r['telemetry'] for a,r in group.items() if r['telemetry'].split()[3]!='0'}
        if bad:faults.append(dict(row=k,failed=bad))
        else:
            assert len({r['telemetry']for r in group.values()})==1 and y[0]==calls and y[1]==0 and y[2]==0
        for a in arms:
            ran=group[a]
            assert float(ran['wall'])<1.7
            rec=(float(ran['wall']),float(ran['cpu']) if ran.get('cpu') else None)
            raw[board][a].append(rec)
    medians={}
    for board,x in sorted(raw.items()):
        medians[board]={
            'wall':{a:st.median(p[0]for p in x[a])for a in arms},
            'cpu':{a:st.median(p[1]for p in x[a])for a in arms}if x['on'][0][1]is not None else None}
    wall={a:sum(x['wall'][a]for x in medians.values())for a in arms}
    cpu={a:sum(x['cpu'][a] for x in medians.values())for a in arms}if all(x['cpu'] for x in medians.values())else None
    return dict(boards=len(raw),pairs=len(rows),exact_pair_tapes=len(rows),shortfalls=faults,
       future_rival_calls=work,rival_calls_avoided=merged,reachability_reused=connected,
       avoid_rival=merged/work,avoid_bfs=connected/work,summed_board_median_wall=wall,summed_board_median_cpu=cpu,
       faster_than_outside=sum(x['wall']['on']<x['wall']['outside'] for x in medians.values()),
       faster_than_off=sum(x['wall']['on']<x['wall']['off'] for x in medians.values()),paired_medians=medians)
d=calculate(list(g.items()))
assert len(d['shortfalls'])==1
case=d['shortfalls'][0]['row'][1];assert case=='0019'
d0=calculate([(k,x)for k,x in g.items() if k[1]!=case])
d1=calculate(list(g2.items()));assert len(d1['shortfalls'])==0
print(json.dumps(dict(original=d,strict_excluding_whole_unmatched_board=d0,cpu_paired_recheck=d1),indent=2))
