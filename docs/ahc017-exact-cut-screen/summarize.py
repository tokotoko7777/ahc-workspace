from pathlib import Path
import collections,csv,json,re,statistics,sys
p=Path(__file__).resolve().parent
summary={}
for split in ['fixed','fixed-eligibility','replay','profile','fixed-floor','replicated-speed','dev','holdout','stress']:
 fp=p/(split+'.csv')
 if not fp.exists():continue
 a=collections.defaultdict(dict)
 for r in csv.DictReader(fp.open()):a[r['arm']][(r['file'],r['rep'])]=r
 ids=sorted(set.intersection(*(set(t) for t in a.values())))
 if not ids:continue
 mode='score' if split in ('dev','holdout','stress') else 'fixed'
 out=dict(candidates=len(a),cases=len({i for i,_ in ids}),rows=len(ids)*len(a),pair={},arms={})
 for k,data in a.items():
    rows=[data[i] for i in ids]
    metric=collections.Counter()
    for r in rows:metric.update({m:int(z) for m,z in re.findall(r'(\w+)=(-?\d+)',r['metrics'])})
    cpu=[float(r['cpu']) for r in rows if r.get('cpu')]
    out['arms'][k]=dict(score=sum(int(r['score']) for r in rows),wall=sum(float(r['wall']) for r in rows),max_wall=max(float(r['wall']) for r in rows),
      median_wall=statistics.median(float(r['wall']) for r in rows),cpu=sum(cpu) if cpu else None,metrics=dict(metric))
    for q,t in a.items():
        w=[float(data[i]['wall'])-float(t[i]['wall']) for i in ids]
        v=[int(data[i]['score'])-int(t[i]['score']) for i in ids]
        q0=[str(data[i]['out_sha'])==str(t[i]['out_sha']) for i in ids]
        out['pair'][k+'_vs_'+q]=dict(wall_wins=sum(x<0 for x in w),score_wtl=[sum(x<0 for x in v),v.count(0),sum(x>0 for x in v)],
         same_out=sum(q0),score_delta=sum(v),wall_delta=sum(w),max_worsening=max(v),without_largest_improvement=sum(v)-min(v))
        if mode=='fixed':assert all(q0)
 summary[split]=out
 print(split,out['cases'],{x:(a['score'],round(a['wall'],3)) for x,a in out['arms'].items()})
(p/'results.json').write_text(json.dumps(summary,indent=2)+'\n')
if 'holdout' in summary and 'stress' in summary:
    h,t=(summary[m] for m in ('holdout','stress'))
    assert h['cases']==t['cases']==12
    m=[m['pair']['selected_vs_old'] for m in (h,t)]
    old=sum(q['arms']['old']['score'] for q in (h,t))
    new=sum(q['arms']['selected']['score'] for q in (h,t))
    wtl=[sum(q['score_wtl'][i] for q in m) for i in range(3)]
    no_big=(new-old) - min(q['score_delta']-q['without_largest_improvement'] for q in m)
    reduction=100*(old-new)/old
    with (p/'adoption-gate.json').open('w') as f:
        proof=dict(passed=all(x['score_delta']<0 for x in m) and reduction>=0.5 and wtl[0]>=13 and no_big<0,
          absolute=[old,new],reduction=reduction,wtl=wtl,without_largest_improvement=no_big,
          holdout=m[0],stress=m[1])
        json.dump(proof,f,indent=2);f.write('\n')
    print(json.dumps(proof))
