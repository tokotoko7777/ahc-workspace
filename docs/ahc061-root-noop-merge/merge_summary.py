from pathlib import Path
from collections import defaultdict
import csv,statistics as st,sys,json
g=defaultdict(dict);board_work=defaultdict(list)
for path in sorted(Path(sys.argv[1]).glob('merge-fixed-*/cases.csv')):
    for r in csv.DictReader(path.open()):
        k=(path.parent.name,r['file']);assert r["arm"] not in g[k]
        g[k][r['arm']]=r
assert len(g)==36 and all(set(x)=={'off','on'} for x in g.values())
saved=roots=total=0
for k,r in g.items():
    a,b=r['off'],r['on']
    assert a['moves']==b['moves'] and a['score']==b['score'] and a['telemetry'].split()[3]==b['telemetry'].split()[3]=='0'
    root_x,root_ab,skip,visited=map(int,b['diag'].split(';')[1].split())
    root_y,ra2,s2,older=map(int,a['diag'].split(';')[1].split())
    assert (s2,ra2)==(0,0) and root_x==root_y and visited+skip==older
    assert max(float(x['wall']) for x in (a,b))<1.7
    saved+=skip;roots+=root_ab;total+=older
    board_work[k[1]].append((float(a['wall']),float(b['wall']),int(a['score'])))
assert len(board_work)==12 and all(len(v)==3 for v in board_work.values())
meds=[sum(st.median(x[i] for x in l) for l in board_work.values()) for i in range(2)]
wall=[sum(x[i] for l in board_work.values() for x in l) for i in range(2)]
print(json.dumps(dict(pairs=len(g),official_independent_legal=len(g)*2,shortfalls=0,all_identical=True,root_shares=roots,
    visited_saved=saved,control_visits=total,saving=saved/total,median_sum_wall=meds,all_wall=wall,
    common_absolute_total=sum(l[0][2] for l in board_work.values())),indent=2))
