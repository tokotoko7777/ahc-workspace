from pathlib import Path
import collections,csv,json,re,statistics,sys
root=Path(__file__).resolve().parent
phases=sys.argv[1:] or ['dev','dev-sparse','selection','holdout','stress']
summary={}
for ph in phases:
    fp=root/(ph+'.csv')
    if not fp.exists():continue
    arms=collections.defaultdict(dict)
    for row in csv.DictReader(fp.open()):arms[row['arm']][row['seed']]=row
    ids=sorted(set.intersection(*(set(v) for v in arms.values())))
    def stats(k,ids):
        r=[arms[k][i] for i in ids]
        z=dict(score=sum(int(q['score']) for q in r),max_wall=max(float(q['wall_s']) for q in r),
               wall_median=statistics.median(float(q['wall_s']) for q in r),
               cases=len(ids))
        perf=collections.Counter()
        for q in r:
            perf.update({a:int(b) for a,b in re.findall(r'(\w+)=(-?\d+)',q['diag'])})
        z.update(diag=dict(perf))
        return z
    def compare(k,v,ids):
        x=[int(arms[k][i]['score']) for i in ids]
        y=[int(arms[v][i]['score']) for i in ids]
        d=[a-b for a,b in zip(x,y,strict=True)]
        return dict(change=sum(d),percent=100*sum(d)/sum(y),wtl=[sum(v<0 for v in d),d.count(0),sum(v>0 for v in d)],
          without_largest_improvement=sum(d)-min(d),best=min(d),worst=max(d),
          maximum_pct_worsening=max(100*delta/base for delta,base in zip(d,y,strict=True)))
    obj=dict(cases=len(ids),measured=len(ids)*len(arms),arms={k:stats(k,ids) for k in arms},pair={})
    for k in arms:
        for v in arms:
            if k!=v:obj['pair'][k+'_vs_'+v]=compare(k,v,ids)
    obj['d_ranges']={}
    base=next(iter(arms))
    for lo,hi in [(5,13),(14,22),(23,30)]:
        keep=[i for i in ids if lo<=int(arms[base][i]['D'])<=hi]
        if keep:obj['d_ranges'][f'{lo}-{hi}']={k:stats(k,keep)['score'] for k in arms}
    summary[ph]=obj
(root/'paired-summary.json').write_text(json.dumps(summary,indent=2)+'\n')
for k,ph in summary.items():
    print(k,ph['cases'],{x:a['score'] for x,a in ph['arms'].items()})
