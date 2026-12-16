#!/usr/bin/env python3
from pathlib import Path
import csv,hashlib,json,statistics,sys,subprocess
from audit_preflight import archive,inputs,calc,calc_check,TOP,WIN,N
official,cases,destination=map(Path,sys.argv[1:4])
seeds,minima,rated,winner,meta=archive(official)
digest,rows=inputs(cases,seeds);meta['ordered_inputs_sha256']=digest
arms={}
arm_paths={}
for raw in sys.argv[4:]:
    name,scored=raw.split('=',1);p=Path(scored);arm_paths[name]=p
    info=[]
    for row in rows:
        q=json.loads((p/(row['file']+'.json')).read_text())
        assert q['case']==row['file'] and q['input_sha']==row['input_sha256'] and 0<q['wall_s']<6
        assert q['score']>0
        info.append(q)
    arms[name]=info
scores={k:[x['score'] for x in v] for k,v in arms.items()}
joint=[min(v) for v in zip(minima,*scores.values(),strict=True)]
res=meta|dict(official_first=TOP,reconstructed_first=calc_check(winner,joint),
 new_minima=sum(x!=y for x,y in zip(joint,minima,strict=True)),arms={},pairwise={})
retro=[calc(r,joint) for r in rated]
res['highest_reconstructed_score']=max(retro)
for name,p in arms.items():
    absolute=scores[name]
    q=calc(absolute,joint)
    assert q==calc_check(absolute,joint)
    res['arms'][name]=dict(fixed=calc(absolute,minima),score=q,absolute_total=sum(absolute),
       rank=1+sum(r>q for r in retro),ties=retro.count(q),all_days_connected=sum(q['disconnected_days']==0 for q in p),
       disconnected_days=sum(q['disconnected_days'] for q in p),maximum_s=max(q['wall_s'] for q in p),
       median_s=statistics.median(q['wall_s'] for q in p),
       independent_overlaps=sum(q['independent'] for q in p),gap=max(retro)-q)
    for r,comp in scores.items():
        d=[x-y for x,y in zip(absolute,comp,strict=True)]
        res['pairwise'][name+'_vs_'+r]=dict(absolute_change=sum(d),wtl=[sum(x<0 for x in d),d.count(0),sum(x>0 for x in d)],
            best=min(d),worst=max(d))
destination.mkdir(parents=True,exist_ok=True)
# Independently score every new denominator, even when not in the fixed sample.
checker_candidates=(official.parent/'independent',official.parent/'run'/'independent-O3',Path.cwd()/'run'/'independent')
checker=next((p for p in checker_candidates if p.is_file()),None)
checks=[]
for i,(old,new) in enumerate(zip(minima,joint,strict=True)):
    if new==old:continue
    key=rows[i]['file']
    for name,records in arms.items():
        if records[i]['score']!=new:continue
        arm=arm_paths[name]
        choices=[arm.parent/(arm.name.replace('scored-',prefix))/(key+'.out') for prefix in ('solutions-','formal-')]
        path=next((p for p in choices if p.is_file()),None)
        assert checker is not None and path is not None
        assert hashlib.sha256(path.read_bytes()).hexdigest()==records[i]['output_sha']
        q=subprocess.run([checker.resolve(),(cases/(key+'.txt')).resolve(),path.resolve()],check=True,capture_output=True,text=True,timeout=35)
        assert list(map(int,q.stdout.split()))==[new,records[i]['disconnected_days']]
        checks.append(dict(file=key,arm=name,old=old,new=new,output_sha=records[i]['output_sha']))
if checks:
    with (destination/'changed-minima-checked.csv').open('w') as f:
        writer=csv.DictWriter(f,fieldnames=list(checks[0]),lineterminator='\n')
        writer.writeheader();writer.writerows(checks)
res['new_minima_independently_checked']=len({row['file'] for row in checks})
assert res['new_minima_independently_checked']==res['new_minima']
for lower in range(0,N,100):
    out=[]
    for i in range(lower,lower+100):
        row=rows[i]|dict(official_min=minima[i],common_min=joint[i],winner_cost=winner[i])
        for k,data in arms.items():
            for pn in ('score','output_sha','wall_s','official_s','disconnected_days','independent'):
                row[k+'_'+pn]=data[i][pn]
        out.append(row)
    with (destination/f'cases-{lower:04d}.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(out[0]),lineterminator='\n');w.writeheader();w.writerows(out)
(destination/'summary.json').write_text(json.dumps(res,indent=2)+'\n')
print(json.dumps({k:v for k,v in res.items() if k!='pairwise'},indent=2))
