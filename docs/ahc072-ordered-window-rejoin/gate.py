#!/usr/bin/env python3
import csv,json,statistics,sys
from pathlib import Path

def check(path,count):
    rows=list(csv.DictReader(open(path)))
    armnames=('old','extra','candidate')
    assert len(rows)==count*3 and {r['arm'] for r in rows}==set(armnames)
    by={a:{r['file']:r for r in rows if r['arm']==a} for a in armnames}
    cur=by['candidate']
    assert len(cur)==count and len({r['seed'] for r in cur.values()})==count
    assert len({r['sha_in'] for r in cur.values()})==count
    for a in armnames:
        assert by[a].keys()==cur.keys()
        for i,r in by[a].items():
            assert r['sha_in']==cur[i]['sha_in'] and r['seed']==cur[i]['seed']
            assert float(r['seconds'])<1.70 and int(r['slimes'])==int(r['M'])
            assert len(r['sha_out'])==64
    def details(ids):
        result={}
        for a in armnames:
            z=by[a]
            sec=[float(z[i]['seconds']) for i in ids]
            result[a]=dict(raw=sum(int(z[i]['score']) for i in ids),max_seconds=max(sec),median_seconds=statistics.median(sec))
            d={i:int(cur[i]['score'])-int(z[i]['score']) for i in ids}
            up=max(ids,key=lambda i:d[i])
            dn=min(ids,key=lambda i:d[i])
            result[a]['W_T_L']=[sum(f(d[i]) for i in ids) for f in (lambda x:x<0,lambda x:x==0,lambda x:x>0)]
            result[a]['worst']=[up,int(z[up]['score']),int(cur[up]['score']),d[up]]
            result[a]['best']=[dn,int(z[dn]['score']),int(cur[dn]['score']),d[dn]]
            losses=[(d[i],d[i]/max(1,int(z[i]['score']))) for i in ids]
            assert all(x<=28 and (x<=12 or y<=.15) for x,y in losses)
        return result
    full=details(list(cur))
    dense=details([i for i,x in cur.items() if int(x['M'])>=90])
    for a in ['old','extra']:
        assert full['candidate']['raw'] <= full[a]['raw']*(.96 if count==90 else .98)
        assert full[a]['W_T_L'][0]>=.75*count
        assert dense['candidate']['raw']<=dense[a]['raw']
    return dict(n=len(cur),all=full,dense90=dense)
res=dict(held=check(sys.argv[1],90),stress=check(sys.argv[2],40),gate=True)
print(json.dumps(res,indent=2))
