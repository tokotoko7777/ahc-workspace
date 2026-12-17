"""Independent descriptive subgroup figures only; does not change frozen gate."""
import csv,json,sys
from pathlib import Path
p=Path(sys.argv[1]);s=Path(sys.argv[2])
a=list(csv.DictReader((p/'positive-compare.csv').open()))
r=[json.loads(z) for z in (p/'raw-results.jsonl').read_text().splitlines()]
v={}
for k,u in [('all',a),*[(k,[g for g in a if g['layer']==k]) for k in ('natural','boundary','highD')],
            *[(k,[g for g in a if g['subgroup']==k]) for k in ('highD-k6-boundary','highD-k6-long')]]:
 q={l:sum(int(z[l]) for z in u) for l in 'ABD'}
 w={a:[int(z[a])-int(z['D']) for z in u if int(z[a]) and int(z['D'])] for a in 'AB'}
 dims={k:dict(gain=sum(z),exclude_max=sum(z)-max(z,default=0),win=sum(x>0 for x in z),tie=z.count(0),
             lose=sum(x<0 for x in z),min=min(z,default=0)) for k,z in w.items()}
 v[k]=dict(n=len(u),summed=q,paired=dims)
d=[x for x in r if x['kind']=='live' and x['arm']=='D' and x['eligible'] and x.get('k6')]
leaf={k:[] for k in ('ops','pours','wraps','charge','leaf','line','outer')}
m=[]
for q in d:
 for k,b in leaf.items():b.append(q['k6'][k])
 if q['k6']['chosen']==30:m.append(q)
off=[x for x in r if x['kind']=='live' and not x['eligible']]
times=[x['wall'] for x in r if x['kind']=='live']
out=dict(abs=v,d_ranges={k:dict(min=min(b),max=max(b),sum=sum(b)) for k,b in leaf.items() if b},
    live_wall=dict(min=min(times),max=max(times)),eligible_q30_chosen=len(m),
    outside_old_branches=dict(k4_applicable=sum(x.get('k4',{}).get('applicable',0) for x in off),
                              k5_logged=sum(bool(x.get('k5')) for x in off),
                              legacy_ready=sum(x.get('render',{}).get('legacy',0) for x in off),
                              moving_ready=sum(x.get('render',{}).get('moving',0) for x in off)),
    maximum_wall_row=max((x['wall'],x['case'],x['label']) for x in r if x['kind']=='live'))
s.write_text(json.dumps(out,indent=2,sort_keys=True)+'\n')
print(json.dumps(out,indent=2,sort_keys=True))
