"""Official same 2,000: retain all previously verified own arms, then add one frozen candidate."""
import argparse,csv,json,hashlib,statistics
from array import array
from collections import Counter
from pathlib import Path
from bisect import bisect_left,bisect_right
from audit_official import N,P,SCALE,FIRST,HASHES,points,add_column

ap=argparse.ArgumentParser()
for k in ('official','prior','new','out'):ap.add_argument(k,type=Path)
a=ap.parse_args()
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def combined(folder,re):
    return [r for p in sorted(folder.glob(re)) for r in csv.DictReader(p.open())]
for f,v in HASHES.items():assert sha(a.official/f)==v
assert sha(a.official/'rank')=='9bb82987225e029b385ea6f07d662b9b07689ce3ff75ea9f36d7568ba6e1de52'
met=list(csv.DictReader((a.official/'metadata').open()))
old=combined(a.prior,'case-*.csv')
recent=sorted(combined(a.new,'formal-*.csv'), key=lambda r:r['case'])
assert len(met)==len(old)==len(recent)==N
assert (a.official/'seeds').read_text().splitlines()==[m['seed'] for m in met]
for i,(m,p,r) in enumerate(zip(met,old,recent)):
    assert r['case']==p['case']==m['file']==f'{i:04d}'
    assert all(r[k]==p[k]==m[k] for k in ('N','M','C','seed'))
    assert r['input_sha']==p['input_sha'] and float(r['ms'])<1960
hist={}
with (a.official/'historical').open() as f:
    ff=csv.reader(f);assert next(ff)[:2]==['rank_min',str(SCALE)]
    for v,*ll in ff:assert v not in hist and len(ll)==N;hist[v]=array('i',map(int,ll))
assert len(hist)==P
keys=list(hist);earlier=('incumbent850','control','candidate')
fixed={k:0 for k in (*earlier,'new')}
archive=[0]*P;existing=[0]*(P+3);merged=[0]*(P+4)
selfs=[[] for _ in range(4)]
minimums=0
def independent_rank(rank2,p):
    q,r=divmod((2*p-rank2)*SCALE,2*p)
    return q+int(r>=p)
a.out.mkdir(parents=True,exist_ok=True)
fields=['case','seed','N','M','C','input_sha','output_sha','old_cost','rhoo_cost','new_cost','time_ms','new_errors','new_missing','new_old_bites','new_rhoo_old_bites','new_fixed','new_common','old_common','rhoo_common']
with (a.out/'cases.csv').open('w') as f:
    wr=csv.DictWriter(f,fields,lineterminator='\n');wr.writeheader()
    for i,data in enumerate(zip(*hist.values())):
        p=old[i];q=recent[i]
        hist_col=sorted((v,j) for j,v in enumerate(data) if v>=0)
        values=[int(p[k+'_cost']) for k in earlier]+[int(q['cost'])]
        rhoo=keys.index('rhoo')
        assert data[rhoo]==int(p['rhoo_cost'])
        ext0=sorted(hist_col+[(v,P+j) for j,v in enumerate(values[:-1])])
        ext1=sorted(ext0+[(values[-1],P+3)])
        minimums+=ext1[0][0]<hist_col[0][0]
        add_column(hist_col,archive,P)
        add_column(ext0,existing,P+3)
        add_column(ext1,merged,P+4)
        counter=Counter(x for x,_ in ext1)
        count=0;rr={}
        for v,k in sorted(counter.items()):rr[v]=2*count+k-1;count+=k
        ff=[]
        for j,(arm,v) in enumerate(zip(fixed,values)):
            r=bisect_left(hist_col,(v,-1))+bisect_right(hist_col,(v,P))
            r0=independent_rank(r,P);assert r0==points(r,P)
            fixed[arm]+=r0
            v1=independent_rank(rr[v],P+4)
            selfs[j].append(v1)
            ff.append(r0)
        vr=independent_rank(rr[data[rhoo]],P+4)
        wr.writerow(dict(**{k:q[k] for k in fields[:7]},old_cost=values[2],rhoo_cost=data[rhoo],new_cost=values[-1],
                     time_ms=q['ms'],new_errors=q['errors'],new_missing=q['missing'],
                     new_old_bites=q['bites'],new_rhoo_old_bites=p['candidate_bites'],
                     new_fixed=ff[-1],new_common=selfs[-1][-1],old_common=selfs[-2][-1],rhoo_common=vr))
assert [sum(v) for v in selfs]==merged[P:]
rhoo=keys.index('rhoo')
assert existing[P+2]==1528231254924 and existing[rhoo]==1985281373098
top=sorted(zip(keys,archive),key=lambda p:-p[1])
official=json.loads((a.official/'rank').read_text())
assert top[0]==FIRST and [x[0] for x in top[:3]]==[x['UserScreenName'] for x in sorted(official,key=lambda x:x['Place'])[:3]]
summary=dict(cases=N,history_users=P,common_users=P+4,history=top[:3],common_top3=sorted(zip(keys,merged),key=lambda p:-p[1])[:3],
             previous_archive_self=existing[P+2],previous_archive_rhoo=existing[rhoo],
             expected_rebuilt=True,updated_minima=minimums,
             fixed=fixed,common=dict(zip(fixed,merged[P:])),new_equivalent_rank=1+sum(v>merged[-1] for v in merged[:P]),
             rhoo=merged[rhoo],gap=merged[rhoo]-merged[-1],max_runtime_ms=max(float(q['ms']) for q in recent),
             median_runtime_ms=statistics.median(float(q['ms']) for q in recent),
             raw_prior=sum(int(p['candidate_cost']) for p in old),
             raw_new=sum(int(q['cost']) for q in recent),
             exact=sum(int(q['errors'])==int(q['missing'])==0 for q in recent),
             wtl=[sum((int(q['cost'])>int(p['candidate_cost']))-(int(q['cost'])<int(p['candidate_cost']))==v for q,p in zip(recent,old)) for v in (-1,0,1)])
(a.out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps(summary,indent=2))
