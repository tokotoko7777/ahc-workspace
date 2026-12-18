from pathlib import Path
import csv,json,statistics,sys
p=Path(sys.argv[1])
rows=[r for f in sorted(p.glob('pilot-*/cases.csv')) for r in csv.DictReader(f.open())]
rmap={}
for x in rows:
    key=(x['file'],x['arm'])
    assert key not in rmap and float(x['wall'])<1.7
    x['score']=int(x['score']);x['wall']=float(x['wall'])
    rmap[key]=x
fields=sorted({k[0] for k in rmap})
arms=('old','strong','more','shadow','conditional')
assert len(fields)==36 and len(rows)==180
out={}
for cohort,test in [('all',lambda x:True),('U>=2',lambda x:int(x['U'])>1),
                    ('M3/4,U>=2',lambda x:int(x['U'])>1 and int(x['M'])<=4),
                    ('M5+,U>=2',lambda x:int(x['U'])>1 and int(x['M'])>=5),('U=1',lambda x:int(x['U'])==1)]:
    t=[f for f in fields if test(rmap[f,'strong'])]
    assert t
    out[cohort]={'n':len(t),'arms':{}}
    for arm in arms:
        samples=[rmap[f,arm] for f in t]
        delta=[rmap[f,arm]['score']-rmap[f,'strong']['score'] for f in t]
        diag=[row['diag'].split(';')[1].split()[:3] for row in samples if ';' in row['diag'] and row['diag'].split(';')[1]]
        out[cohort]['arms'][arm]={
            'score':sum(x['score'] for x in samples),'delta_to_strong':sum(delta),
            'no_max_gain':sum(delta)-max(0,max(delta)),
            'wtl':list(map(lambda a:sum((d>0)-(d<0)==a for d in delta),(1,0,-1))),
            'dialogue_same_as_strong':sum(rmap[f,arm]['moves']==rmap[f,'strong']['moves'] for f in t),
            'peak_wall_seconds':max(x['wall'] for x in samples),'median_wall_seconds':statistics.median(x['wall'] for x in samples),
            'checked_offered_played':[sum(map(int,b)) for b in zip(*diag)] if diag else [0,0,0],
        }
json.dump(out,sys.stdout,indent=2,ensure_ascii=False);print()
