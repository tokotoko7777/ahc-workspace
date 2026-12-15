#!/usr/bin/env python3
import collections,csv,pathlib,statistics,sys
root=pathlib.Path(sys.argv[1])
for g in ["dev_v1","dev","holdout","bare"]:
    f=root/g/"results.csv"
    if not f.exists():f=root/f"{g}.csv"
    if not f.exists():continue
    print(g)
    arms=collections.defaultdict(dict)
    for r in csv.DictReader(f.open()):
        assert not r["model"] or int(r["model"])==int(r["score"])
        arms[r["arm"]][r["seed"]]=r
    for k,v in arms.items():
        info=lambda q:sum(int(x.get(q,"") or 0) for x in v.values())
        print(k,len(v),info("score"),f'max {max(float(x["wall_s"]) for x in v.values()):.6f}s',
            f'roots {info("roots")}, depth10 {info("depth10")}, A-weight at depth10 {info("weight_at_10")}',
            f'prefixGain {info("terminal_gain")}, terminal accepted {info("terminal_moved")}, '
            f'terminal pair changes {info("terminal_both")}, at least one single invalid {info("terminal_requires")}')
    for a,b in [("dev_old","dev_stage"),("dev_old","dev_single"),("dev_old","dev_pair"),("dev_stage","dev_pair"),
                ("dev_cont","dev_finish"),("dev_old","dev_finish"),("cont","finish"),("old1350","finish"),
                ("bare_old","bare_terminal")]:
        if a not in arms or b not in arms:continue
        values=[]
        for s,r in arms[a].items():
            z=arms[b][s]
            assert r["input_sha"]==z["input_sha"]
            if r["common_hash"] and z["common_hash"]:assert r["common_hash"]==z["common_hash"]
            values.append((s,int(r["score"]),int(z["score"])))
        x=sum(u for s,u,v in values);y=sum(v for s,u,v in values)
        w=sum(v>u for s,u,v in values);t=sum(v==u for s,u,v in values)
        print(f'{a} -> {b}: {x}->{y} ({y-x:+}, {(y/x-1)*100:+.5f}%), {w}/{t}/{len(values)-w-t}, worst {min((v/u,s,u,v) for s,u,v in values)}')
    print()
p=root/"fixed.csv"
if p.exists():
    fixed=list(csv.DictReader(p.open()))
    q=lambda t:sum(int(r[t]) for r in fixed)
    z=lambda t:sum(float(r[t]) for r in fixed)
    print('fixed',len(fixed),q('base'),q('score'),q('accepted'),q('both'),q('requires'),
          q('slow_evals'),q('fast_evals'),f"{z('slow_s'):.6f}->{z('fast_s'):.6f}s")
