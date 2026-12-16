#!/usr/bin/env python3
"""Case, D-stratum, aggregate and guard decisions, independent of prose."""
import csv,hashlib,json,math,os,platform,re,statistics,sys
from collections import Counter
from pathlib import Path
base=Path(__file__).resolve().parent.parent
stages=[
 ('initdev','old-init'),('fulldev','hard'),('rebuilddev','hard'),('regretdev','hard'),
 ('fixeddev','hard-fixed'),('auditdev','hard-init'),('timedev','hard'),('densedev','hard')]
meta={}
for tag,ref in stages:
    f=base/'results'/(tag+'.csv')
    if not f.exists():continue
    rows=list(csv.DictReader(f.open()))
    scores={}
    for j in rows:
        assert int(j['disconnected'])==0 and 0<float(j['wall'])<6
        scores.setdefault(j['arm'],{})[j['file']]=j
    refs=scores[ref];ids=list(refs)
    for x in scores.values():assert set(x)==set(ids)
    def group(keys,detail=False):
        arm={}
        for k,x in scores.items():
            delta=[int(x[s]['score'])-int(refs[s]['score']) for s in keys]
            assert all(int(x[s]['score'])>0 for s in keys)
            ctr=Counter()
            if detail:
                for j in keys:ctr.update({k:int(y) for k,y in re.findall(r'(\w+)=(-?\d+)',x[j]['metrics'])})
            arm[k]={'score':sum(int(x[s]['score']) for s in keys),'diff':sum(delta),
                    'W-T-L':[sum(z<0 for z in delta),sum(z==0 for z in delta),sum(z>0 for z in delta)],
                    'geo_ratio':math.exp(statistics.mean(math.log(int(x[s]['score'])/int(refs[s]['score'])) for s in keys)),
                    'without_best':sum(delta)-min(0,min(delta)),
                    'largest_improve':([keys[delta.index(min(delta))],min(delta)] if min(delta)<0 else None),
                    'worst':([keys[delta.index(max(delta))],max(delta)] if max(delta)>0 else None),
                    'max_regression_percent':max((int(x[s]['score'])/int(refs[s]['score'])-1)*100 for s in keys),
                    'same_byte':sum(x[s]['out_sha']==refs[s]['out_sha'] for s in keys),
                    'cpu':round(sum(float(x[s]['cpu']) for s in keys),5),
                    'max_wall':max(float(x[s]['wall']) for s in keys),
                    'counters':dict(ctr)}
        return arm
    bands=dict(all=group(ids,True),
       low_D=group([s for s in ids if int(refs[s]['D'])<=13]),
       mid_D=group([s for s in ids if 14<=int(refs[s]['D'])<=22]),
       high_D=group([s for s in ids if int(refs[s]['D'])>=23]),
       tight=group([s for s in ids if int(refs[s]['bucket'])%2==0]),
       loose=group([s for s in ids if int(refs[s]['bucket'])%2]))
    meta[tag]={'baseline':ref,'outputs':len(rows),'unique_case_outputs':len(set((x['input_sha'],x['out_sha']) for x in rows)),
       'distinct_inputs':len(ids),'file_sha':hashlib.sha256(f.read_bytes()).hexdigest(),'bands':bands,
       'max_wall':max(float(i['wall']) for i in rows)}
    print(tag,ref,len(ids),[(k,v['score'],v['W-T-L'],v['without_best'],round(100*(v['geo_ratio']-1),3),v['max_wall']) for k,v in bands['all'].items()])
(base/'results'/'master-summary.json').write_text(json.dumps(meta,indent=2)+'\n')
