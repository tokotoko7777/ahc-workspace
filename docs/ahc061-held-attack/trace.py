"""Verify all fresh dialogues, then summarize actual strikes separately from rollout bonuses."""
import csv,sys,gzip,re,hashlib,json,statistics
from pathlib import Path
from collections import defaultdict,Counter
base,d,folder=map(Path,sys.argv[1:])
sys.path.insert(0,str(base.resolve()))
from replay import replay,sha
from board_history import history
inputs=d/'inputs'/'active'
idx={r['file']:r for r in csv.DictReader((inputs/'meta.csv').open())}
arms=defaultdict(Counter);tapes=defaultdict(dict)
per=[]
for f in sorted((d/'runs').glob('batch-*/cases.csv')):
    trace=folder/f.parent.name
    for row in csv.DictReader(f.open()):
        name=row['file'];arm=row['arm']
        meta=idx[name]
        inp=inputs/'in'/(name+'.txt')
        assert sha(inp)==meta['sha256']
        log=gzip.decompress((trace/(name+'-'+arm+'-0.log.gz')).read_bytes())
        requests=[list(map(int,z.split())) for z in re.findall(rb'^Turn (.+)$',log,re.M)]
        assert hashlib.sha256(repr(requests).encode()).hexdigest()==row['moves']
        expected=str(replay(inp.read_bytes(),requests))
        assert expected==row['score']
        for pat in [rb'^Score = (\d+)$',rb'^Raw score = (\d+)$']:
            assert re.findall(pat,log,re.M)==[expected.encode()]
        path=history(inputs,trace,name,arm,int(row['M']),True)
        assert path[-1]['raw']==int(expected)
        flags=[False];stats=Counter(dict(strikes=0,successes=0,leader=0,home_value=0,damage=0,blocked=0))
        for t in range(1,100):
            prev=path[t-1];after=path[t]
            owner,level,V=prev['cells']
            pawn=prev['pieces'][0];a=requests[t][0]
            aim=owner[a]>0 and level[a]>1
            flags.append(aim)
            if not aim:continue
            assert after['pieces'][0]==pawn and after['cells'][0][pawn]==0 and after['cells'][1][pawn]==level[pawn]
            ok=a not in requests[t][1:]
            assert (after['cells'][1][a]==level[a]-1)==ok
            stats['strikes']+=1
            stats['leader']+=int(owner[a]==prev['leader'])
            stats['successes']+=int(ok)
            stats['blocked']+=int(not ok)
            stats['home_value']+=V[pawn]
            stats['damage']+=int(ok)*V[a]
        arms[arm].update(stats)
        tapes[name][arm]=(requests,flags,int(expected))
        per.append(dict(file=name,arm=arm,M=int(row['M']),U=int(row['U']),**stats))
comparisons={}
for a,b in [('exact','strong'),('any','strong'),('exact','any'),('attack','strong'),('home','strong'),('return','strong')]:
    c=Counter()
    for name,t in tapes.items():
        x,fx,sx=t[a];y,fy,sy=t[b]
        assert len(x)==len(y)==100
        i=next((i for i,(v,w) in enumerate(zip(x,y)) if v!=w),None)
        if i is None:
            c['same']+=1;continue
        assert x[i][1:]==y[i][1:]
        case='both' if fx[i] and fy[i] else 'left' if fx[i] else 'right' if fy[i] else 'neither'
        c[case]+=1;c[case+'_sum']+=sx-sy
    comparisons[a+'-'+b]=c
assert len(per)==300 and len(tapes)==30
with (d/'attacks.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=per[0].keys(),lineterminator='\n')
    w.writeheader();w.writerows(per)
obj={'arms':arms,'first_difference':comparisons}
(d/'attacks.json').write_text(json.dumps(obj,indent=2)+'\n')
for a in sorted(arms):print(a,*[arms[a][k] for k in ('strikes','successes','leader','damage')])
print(comparisons['exact-strong'],comparisons['exact-any'])
