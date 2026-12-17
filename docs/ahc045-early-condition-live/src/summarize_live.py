#!/usr/bin/env python3
import csv,json,statistics,sys
from pathlib import Path
f=Path(sys.argv[1])
table=list(csv.DictReader(f.open()))
cohorts=sorted({x['cohort']for x in table})
out={};close=True
def integer(row,k):return int(row[k])
for co in cohorts:
    rows=[r for r in table if r['cohort']==co]
    names=sorted({r['file']for r in rows})
    maps={i:{r['file']:r for r in rows if int(r['arm'])==i}for i in range(5)}
    assert all(set(x.values().__iter__().__next__().keys())==set(rows[0].keys()) and set(x)==set(names)for x in maps.values())
    active=[k for k in names if integer(maps[0][k],'early')>=3]
    inactive=[k for k in names if k not in active]
    mismatch=[(k,j,integer(maps[j][k],'early')) for k in names for j in range(1,5)
              if maps[0][k]['early_sha']!=maps[j][k]['early_sha']]
    arm_issues={j:[k for k in active if integer(maps[j][k],'complete')!=8]for j in (2,3,4)}
    group_delta={j:sum(maps[0][k]['group_hash']!=maps[j][k]['group_hash'] for k in names) for j in range(1,5)}
    maxwall={j:max(float(r['wall'])for r in x.values())for j,x in maps.items()}
    avgfit={j:round(statistics.mean(int(x[k]['fit_us'])for k in active),1) if active else 0 for j,x in maps.items()}
    one={'count':len(names),'active':active,'inactive':inactive,'prefix_changes':mismatch,'fit_fallbacks':arm_issues,
         'group_changes_including_wall_jitter':group_delta,
         'max_wall':maxwall,'fit_us_mean_active':avgfit,
         'queries':{j:sum(int(y['queries'])for y in x.values())for j,x in maps.items()},
         'totals':{j:sum(int(y['score'])for y in x.values())for j,x in maps.items()}}
    def cmp(j,inds):
        meta=[(k,integer(maps[j][k],'score'),integer(maps[3][k],'score'))for k in inds]
        if not meta:return {}
        d=[v-w for _,v,w in meta]
        worst=max(((w-v)/v,k,v,w)for k,v,w in meta)
        best=max((v-w,k,v,w)for k,v,w in meta)
        base=sum(z for _,z,_ in meta)
        return {'matched':len(d),'old_sum':base,'new_sum':sum(w for k,v,w in meta),'old_less_new':sum(d),
            'improve_fraction':sum(d)/base,'max_improvement_excluded':sum(d)-max(0,max(d)),
            'W_T_L':[sum(u>0 for u in d),sum(u==0 for u in d),sum(u<0 for u in d)],
            'worst':worst,'best':best}
    one['vs']={j:{'all':cmp(j,names),'active':cmp(j,active),'inactive':cmp(j,inactive)}for j in (0,1,2,4)}
    out[co]=one
print(json.dumps(out,indent=2))
