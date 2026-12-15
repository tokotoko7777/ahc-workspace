#!/usr/bin/env python3
import collections,csv,pathlib,statistics,sys
root=pathlib.Path(sys.argv[1])
def split(x,y,label):
    k=list(x.keys()&y.keys())
    assert len(x)==len(y)==len(k),(label,len(x),len(y),len(k))
    if not k:return
    q=[(s,int(x[s]['score']),int(y[s]['score']),int(x[s]['m'])) for s in sorted(k)]
    for s in k:
        assert x[s]["input_sha"]==y[s]["input_sha"]
    def compare(part,string):
        if not part:return
        a=sum(u for s,u,v,M in part);b=sum(v for s,u,v,M in part)
        w=sum(v>u for s,u,v,M in part);t=sum(v==u for s,u,v,M in part)
        ratios=[(v/u,s,u,v,M) for s,u,v,M in part]
        print(f"{label} {string}: n={len(part)}, {a}->{b} delta {b-a:+}, {(b/a-1)*100:+.5f}%, W/T/L {w}/{t}/{len(part)-w-t};",
              f"paired-mean {(statistics.mean(z[0] for z in ratios)-1)*100:+.5f}%, median {(statistics.median(z[0] for z in ratios)-1)*100:+.5f}%",
              "worst",min(ratios),"best",max(ratios))
    compare(q,"all")
    compare([g for g in q if g[3]<=200],"M<=200")
    compare([g for g in q if g[3]>200],"M>200")
    print(f"{label} delta excluding largest absolute gain: {sum(v-u for s,u,v,M in q)-max(v-u for s,u,v,M in q):+}")
for group in ("dev","holdout","stress","bare","sparse"):
    p=root/group/"results.csv"
    if not p.exists():p=root/f"{group}.csv"
    if not p.exists():continue
    a=collections.defaultdict(dict)
    print(group)
    for r in csv.DictReader(p.open()):
        assert int(r['score'])==int(r['system_score'])
        assert not r["model_score"] or r["model_score"]==r["score"]
        a[r["arm"]][r["seed"]]=r
    for label,d in a.items():
        rows=d.values()
        total=lambda k:sum(int(x.get(k) or 0) for x in rows)
        print(label,len(rows),total('score'), "max",max(float(x['wall']) for x in rows),
          'station',total('stations'),'final_rate',total('final_income'),'pairs',total('pair_evals'),
          'poor',total('poor'),'winning_poor',total('winning_poor'),'winning_zero',total('winning_zero'),
          'winning_shared',total('winning_shared'),'old openings',total('opens'),
          'explored openings',total('explored_openings'))
    if "portfolio" in a and "saved_shapes" in a and len(a["portfolio"])==len(a["saved_shapes"]):
        a["old_best"]={k:max([v,a["saved_shapes"][k]],key=lambda r:int(r["score"])) for k,v in a["portfolio"].items()}
    for x,y in [('portfolio','profitable'),('old_best','profitable'),('old_best','joint'),('profitable','joint'),('bare_profitable','bare_joint')]:
        if x in a and y in a and a[x].keys()==a[y].keys():split(a[x],a[y],f"{x}->{y}")
    print()
g=root/"fixed_speed.csv"
if g.exists():
    records=collections.defaultdict(dict)
    for row in csv.DictReader(g.open()):records[row["file"]][row["experiment"]]=row
    for d in records.values():
        for key in ("hash","rounds","pair_evals"):assert d["fixed_fast"][key]==d["fixed_slow"][key]
    def t(arm,key,conv=float):return sum(conv(d[arm][key]) for d in records.values())
    a,b=[t(arm,'wall') for arm in ("fixed_slow","fixed_fast")]
    print("fixed-equivalent",len(records),t("fixed_slow","rounds",int),t("fixed_slow","pair_evals",int),
          f"{a:.9f}->{b:.9f}s ({a/b:.3f}x)")
