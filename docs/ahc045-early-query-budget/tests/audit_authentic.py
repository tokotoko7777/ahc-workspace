"""Local inference in the shared historical cohort. Reads numeric matrix only."""
import argparse,csv,hashlib,json
from array import array
from collections import Counter
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path
p=argparse.ArgumentParser()
for a in ("archive","prior","records","inputs","out"):p.add_argument(a,type=Path)
a=p.parse_args()
N=3000;scale=10**9
hashes={
    "seeds":"e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618",
    "input":"aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2",
    "result":"126880ede7e13358d79d5217c5c0fbcbd0d069bed868af1df62a3a93c38dcaaf"
}
for f,h in hashes.items():assert hashlib.sha256((a.archive/f).read_bytes()).hexdigest()==h
with (a.archive/"result").open() as fp:
    z=csv.reader(fp)
    assert next(z)[:2]==["min",str(scale)]
    hist={}
    for player,*v in z:
        assert len(v)==N and player not in hist
        hist[player]=array('q',map(int,v))
assert len(hist)==1299
base=[min(s for s in z if s>0) for z in zip(*hist.values(),strict=True)]
def pts(m,c):return (2*scale*m+c)//(2*c) if c>0 else 0
def independent(m,c):return int((Decimal(scale)*m/c).quantize(Decimal(1),rounding=ROUND_HALF_UP)) if c>0 else 0
def result(A,B,d):return Counter("wins" if d*(x-y)>0 else "losses" if d*(x-y)<0 else "ties" for x,y in zip(A,B,strict=True))
def inspect(common,person,arm):
    scores={name:sum(pts(m,s) for m,s in zip(common,old,strict=True)) for name,old in hist.items()}
    us=sum(pts(m,s) for m,s in zip(common,person,strict=True))
    assert us==sum(independent(m,s) for m,s in zip(common,person,strict=True))
    winner_score=scores['nikaj']
    assert winner_score==sum(independent(m,s) for m,s in zip(common,hist['nikaj'],strict=True))
    tops=sorted(((s,n) for n,s in scores.items()),reverse=True)[:3]
    return dict(label=arm,score=us,nikaj=winner_score,delta_to_nikaj=winner_score-us,
                rank_eq=1+sum(s>us for s in scores.values()),ties=sum(s==us for s in scores.values()),
                leaders=tops,minima_changed=sum(m!=b for m,b in zip(common,base,strict=True)))
meta=list(csv.DictReader((a.archive/"input").open()))
seeds=(a.archive/"seeds").read_text().splitlines()
def records(d,pattern):
    q={}
    for f in sorted(d.glob(pattern)):
        for r in csv.DictReader(f.open()):
            k=r['file'];assert k not in q;q[k]=r
    assert len(q)==N
    return q
old=records(a.prior,"cases-*.csv");new=records(a.records,"formal-*.csv")
O=[];C=[];san={}
for i,r in enumerate(meta):
    k=f"{i:04}";A=old[k];B=new[k]
    assert r["file"]==k and A["seed"]==B["seed"]==r["seed"]==seeds[i]
    assert all(r[q]==A[q.lower()]==B[q.lower()] for q in ("M","Q","L","W"))
    assert B["arm"]=="candidate" and 0<int(B["score"]) and int(B["queries"])<=400
    assert int(B['exact_small'])+int(B['subset_small'])==int(B['eligible_small'])
    assert float(B['wall'])<2
    h=hashlib.sha256((a.inputs/(k+'.txt')).read_bytes()).hexdigest()
    assert h==A['input_sha']==B['input_sha']
    assert int(A["archive_best"])==base[i] and int(A["nikaj_raw"])==hist['nikaj'][i]
    x=int(A["candidate"]);y=int(B["score"]);O.append(x);C.append(y)
    san[k]=dict(file=k,seed=r["seed"],m=r["M"],q=r["Q"],l=r["L"],w=r["W"],input_sha=h,
                incumbent=x,candidate=y,archive_best=base[i],nikaj_raw=hist['nikaj'][i],wall=B['wall'],cpu=B['solver_cpu'],
                queries=B['queries'],exact_small=B['exact_small'],subset_small=B['subset_small'],
                eligible_small=B['eligible_small'],cut_gain=B['cut_gain'],reuse_actions=B['reuse_actions'],
                reuse_superset=B['reuse_superset'],query_hash=B['query_hash'],output_sha=B['output_sha'])
assert len(meta)==len(O)==len(C)==N
mo=list(map(min,zip(base,O,strict=True)));mn=list(map(min,zip(base,C,strict=True)));mf=list(map(min,zip(base,O,C,strict=True)))
result0=inspect(base,O,"official archives fixed: incumbent")
assert result0['nikaj']==2988855588054
ra=inspect(mo,O,"one comparable entry: incumbent")
assert ra['score']==2214417096692 and ra['rank_eq']==132
rn=inspect(mn,C,"one comparable entry: candidate")
a.out.mkdir(parents=True,exist_ok=True)
for i,z in enumerate(san.values()):
    z.update(incumbent_basis=mo[i],candidate_basis=mn[i],mutual_basis=mf[i],candidate_points=pts(mn[i],C[i]),
             incumbent_points=pts(mo[i],O[i]),nikaj_at_candidate_points=pts(mn[i],hist["nikaj"][i]))
items=list(san.values())
for n in range(0,N,100):
    with (a.out/f"cases-{n//100:02}.csv").open("w") as f:
        w=csv.DictWriter(f,fieldnames=list(items[0]),lineterminator='\n');w.writeheader();w.writerows(items[n:n+100])
report=dict(n=N,cohort=len(hist),incumbent=ra,candidate=rn,candidate_fixed_archive=inspect(base,C,"fixed archive: candidate"),
            common_incumbent=inspect(mf,O,"shared minima: incumbent"),common_candidate=inspect(mf,C,"shared minima: candidate"),
            raw_incumbent=sum(O),raw_candidate=sum(C),wtl_raw=result(C,O,-1),
            max_raw_regression_pct=100*max(y/x-1 for x,y in zip(O,C)),max_wall=max(float(x["wall"]) for x in new.values()),
            local_cut_gain=sum(int(x["cut_gain"]) for x in new.values()),reuse_actions=sum(int(x["reuse_actions"]) for x in new.values()),
            reuse_superset=sum(int(x["reuse_superset"]) for x in new.values()),
            own_changed_minima=rn['minima_changed'],eligible_small=sum(int(x['eligible_small']) for x in san.values()),
            exactly_via_subset_small=sum(int(x['subset_small']) for x in san.values()))
(a.out/"summary.json").write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
print(json.dumps(report,ensure_ascii=False,indent=2))
