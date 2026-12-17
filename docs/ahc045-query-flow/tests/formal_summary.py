"""Descriptive official-result decomposition. Run only after all 3,000 cases score."""
from pathlib import Path
import csv,json,statistics,itertools
r=Path('authentic/audit')
def rows(base,pat):
    z={}
    for f in sorted(base.glob(pat)):
        for x in csv.DictReader(f.open()):
            assert x['file'] not in z
            z[x['file']]=x
    assert len(z)==3000
    return z
out=rows(r,'cases-*.csv');data=rows(Path('authentic/rows'),'formal-*.csv')
before=[]
for i,a in sorted(out.items()):
    x=data[i]
    assert a['input_sha']==x['input_sha'] and a['candidate']==x['score'] and a['queries']==x['queries']
    b=int(a['incumbent']);c=int(a['candidate']);d=int(a['mutual_basis']);n=int(a['nikaj_raw'])
    def pts(v):return (2*10**9*d+v)//(2*v) if v>0 else 0
    f=dict(i=i,old=b,new=c,rank_old=pts(b),rank_new=pts(c),rank_leader=pts(n))
    f.update({k:int(x[k]) for k in ['m','l','cover','early','queries','adapt','late','far_q','far_solved','passive','core_q','core_changes','core_gain','repart_gain','three_gain','three_changes','initial','final_mst','shadow_score']})
    f.update(wall=float(x['wall']),cpu=float(x['solver_cpu']))
    before.append(f)
def stats(z):
    if not z:return dict(n=0)
    x={k:sum(t[k] for t in z) for k in ['old','new','rank_old','rank_new','rank_leader','queries','early','far_q','far_solved','passive','core_q','core_changes','core_gain','repart_gain','three_gain','three_changes','initial','final_mst','shadow_score']}
    assert x['shadow_score']-x['new']==x['core_gain']
    base=x['old'];delta=x['new']-base
    seq=[a['new']-a['old'] for a in z]
    j=max(z,key=lambda a:a['new']/a['old'])
    return dict(n=len(z),raw_pct=100*delta/base,without_best=delta-min(seq),worst_pct=100*(j['new']/j['old']-1),worst_file=j['i'],
                w=sum(q<0 for q in seq),t=seq.count(0),l=sum(q>0 for q in seq),longest3=max([0]+[len(list(v)) for k,v in itertools.groupby(100*a['new']>103*a['old'] for a in z) if k]),
                rank_delta=x['rank_new']-x['rank_old'],rank_gap=x['rank_leader']-x['rank_new'],
                proof_gain_cases=sum(q['core_gain']>0 for q in z),max_wall=max(q['wall'] for q in z),max_cpu=max(q['cpu'] for q in z),sum=x)
parts=dict(all=before)
for typ,indices in [('m',[(1,49),(50,149),(150,299),(300,400)]),('l',[(3,6),(7,10),(11,15)])]:
    for a,b in indices:parts[f'{typ}{a}-{b}']=[v for v in before if a<=v[typ]<=b]
parts['small-old-scope']=[a for a in before if a['cover']>=400]
parts['paid-repartition']=[a for a in before if a['core_q']>0]
parts['terminal-changed']=[a for a in before if a['core_changes']>0]
parts['three-changed']=[a for a in before if a['three_changes']>0]
digest={k:stats(a) for k,a in parts.items()}
official=json.loads((r/'summary.json').read_text())
assert digest['all']['rank_delta']==official['common_candidate']['score']-official['common_incumbent']['score']
assert digest['all']['rank_gap']==official['common_candidate']['delta_to_nikaj']
(r/'structural-summary.json').write_text(json.dumps(digest,indent=1)+'\n')
for k,x in digest.items():
 if x['n']:print(k,x['n'],round(x['raw_pct'],4),x['w'],x['l'],x['rank_delta'],x['sum']['queries'],x['sum']['core_gain'])
