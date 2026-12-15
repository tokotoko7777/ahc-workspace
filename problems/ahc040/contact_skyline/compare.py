#!/usr/bin/env python3
"""Summaries use sums of official absolute cost (lower better)."""
import collections,csv,math,pathlib,statistics,sys
root=pathlib.Path(sys.argv[1])
name=["dev_v1","dev","holdout","edge","bare"]
for group in name:
    file=root/group/"results.csv" if (root/group/"results.csv").exists() else root/f"{group}.csv"
    if not file.exists():continue
    d=collections.defaultdict(dict)
    for r in csv.DictReader(file.open()):
        assert int(r["score"])==int(r["official"])
        d[r["arm"]][r["seed"]]=r
    print(group)
    for a,v in d.items():
        count=len(v)
        eq=sum(int(x["eq_refs"]) for x in v.values())
        wrong=sum(int(x["eq_wrong"]) for x in v.values())
        used=sum(int(x["used"]) for x in v.values())
        maxdt=max(float(x["wall_s"]) for x in v.values())
        work=sum(int(x["proposals"]) for x in v.values())
        if work<0:work=-1
        print(f'{a:10} n={count} sum={sum(int(x["score"]) for x in v.values())} max_time={maxdt:.6f} boxes={used} eq={eq}/{wrong} work={work}')
    for a,b in [("incumbent","mixed"),("incumbent","suffix"),("fast","fresh"),("fast","suffix"),("fresh","suffix"),("robust","post"),("fastbare","suffixbare")]:
        if a not in d or b not in d:continue
        pairs=[]
        for k,old in d[a].items():
            new=d[b][k]
            assert new["input_sha256"]==old["input_sha256"]
            if {a,b}<={"mixed","fast","suffix","fresh"} or a in {"robust","fastbare"}:
                assert new["prefix_sha256"]==old["prefix_sha256"]
            if a=="robust":
                assert new["proposals"]==old["proposals"] and new["eq_refs"]==old["eq_refs"]
            pairs.append((k,int(old["score"]),int(new["score"])))
        wins=sum(v<u for k,u,v in pairs);ties=sum(v==u for k,u,v in pairs)
        count=len(pairs)
        agg=sum(v for k,u,v in pairs)/sum(u for k,u,v in pairs)
        worst=max((v/u,k,u,v) for k,u,v in pairs)
        print(f'{a:10}->{b:10} delta={sum(v-u for k,u,v in pairs):+}, pct={(agg-1)*100:+.5f}%, W/T/L={wins}/{ties}/{count-wins-ties}, worst={worst}')
    if "mixed" in d and "fast" in d:
        print("exact mixed vs fast transcripts:",sum(d["mixed"][k]["output_sha256"]==x["output_sha256"] for k,x in d["fast"].items()))
    if "post" in d:
        v=list(d["post"].values())
        n=sum(int(x["n_dims"]) for x in v)
        print("cases with any accepted equation",sum(int(x["eq_refs"])>0 for x in v))
        print("sse/accuracy:",n,
              *(round(math.sqrt(sum(float(x[k]) for x in v)/n),6) for k in ("sse_prior","sse_after")))
    print()
