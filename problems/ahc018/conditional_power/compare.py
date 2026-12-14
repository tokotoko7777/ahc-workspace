"""Paired route-policy comparison and fixed historical trajectory attribution."""
import csv
from pathlib import Path
import statistics
import subprocess
import sys
from validate import COSTS,METRICS,rows,load_case,official,replay


def fixed_path(binary,L):
    es=list(L.episodes.values())
    raw="".join(" ".join(map(str,e[:7]))+"\n" for e in es).encode()
    out=subprocess.check_output([binary],input=raw,timeout=5)
    got=[tuple(map(int,line.split())) for line in out.splitlines()]
    assert len(got)==len(es)
    energy=sum(L.probes.values())
    turns=len(L.probes)
    overshoot=L.overshoot-sum(L.paid[p]-L.h[p] for p in L.episodes)
    for (inc,ct,spent),e in zip(got,es,strict=True):
        c,paid,kind,band,center,scale,truth,old_cost,old_count=e
        assert ct>0 and spent>=truth and inc==c*ct+spent-paid
        energy+=inc
        turns+=ct
        overshoot+=spent-truth
    return energy,turns,overshoot,len(es)


def route_delta(a,b):
    before,after=set(a.bracket),set(b.bracket)
    both=before&after
    return len(both),len(before-after),len(after-before)


def run(tester,casedir,flat,rolling,probes,conditional,offline,csvpath,fixedpath):
    modes=[("flat",flat),("rolling",rolling),("probes",probes),("conditional",conditional)]
    with csvpath.open("w",newline="") as f, fixedpath.open("w",newline="") as z:
        wr=csv.writer(f,lineterminator="\n")
        wr.writerow(("split","seed","c","water","houses","arm","seconds",*METRICS))
        wr2=csv.writer(z,lineterminator="\n")
        wr2.writerow(("split","seed","c","water","houses","original_cost","fixed_cost",
                      "original_commands","fixed_commands","original_overshoot","fixed_overshoot",
                      "probe_cost","replayed_openings","shared_broken","old_only_broken","new_only_broken"))
        i=0
        for row in rows(casedir/"cases.csv"):
            if row["split"] not in ("dev","holdout"): continue
            raw=load_case(casedir,row)
            ledgers={}
            first=tuple(row[k] for k in ("split","seed","c","water","houses"))
            for arm,exe in modes[i%len(modes):]+modes[:i%len(modes)]:
                trace,cost,elapsed=official(tester,exe,raw)
                L=replay(raw,trace,arm=="probes")
                assert cost==L.cost and L.c==int(row["c"])
                wr.writerow((*first,arm,f"{elapsed:.6f}",*L.summary()))
                ledgers[arm]=L
            L=ledgers["probes"]
            energy,ct,overshoot,n=fixed_path(offline,L)
            wr2.writerow((*first,L.cost,energy,L.commands,ct,L.overshoot,overshoot,
                           sum(L.probes.values()),n,*route_delta(L,ledgers["conditional"])))
            i+=1
            f.flush()
            z.flush()
            if i%8==0:
                print(f"official and independent: {i} paired cases",flush=True)


def pair(x,y,ids,tag):
    ratios=[v/u for u,v in zip(x,y,strict=True)]
    order=sorted(ratios)
    win=sum(t<1 for t in ratios)
    tie=sum(t==1 for t in ratios)
    print(tag,"sum",sum(y),"/",sum(x),"ratio",sum(y)/sum(x),
          "W/T/L",win,tie,len(ratios)-win-tie,"avg",statistics.mean(ratios),
          "median",statistics.median(ratios),"p90",order[(len(order)*9+9)//10-1],
          ">10%/>25%",sum(q>1.10 for q in ratios),sum(q>1.25 for q in ratios),
          "max",max(ratios),ids[ratios.index(max(ratios))])


def analyze(csvpath,fixedpath):
    cs=rows(csvpath)
    fs=rows(fixedpath)
    for split in ("dev","holdout"):
        subset=[r for r in cs if r["split"]==split]
        if not subset: continue
        a={arm:{r["seed"]:r for r in subset if r["arm"]==arm} for arm in ("flat","rolling","probes","conditional")}
        out=[r for r in fs if r["split"]==split]
        ids=list(a["flat"])
        print(split,len(ids))
        for key,g in a.items():
            vals=g.values()
            print(key,"sums",*[sum(int(x[col]) for x in vals) for col in METRICS],
                  "median,max time",statistics.median(float(x["seconds"]) for x in vals),
                  max(float(x["seconds"]) for x in vals))
        for k in ("flat","rolling","probes"):
            pair([int(a[k][i]["cost"]) for i in ids],[int(a["conditional"][i]["cost"]) for i in ids],ids,"conditional/"+k)
        pair([int(x["original_cost"]) for x in out],[int(x["fixed_cost"]) for x in out],
             [x["seed"] for x in out],"fixed/probes")
        print("shift (shared / old only / new only)",
              [sum(int(r[k]) for r in out) for k in ("shared_broken","old_only_broken","new_only_broken")])
        for c in COSTS:
            grp=[i for i in ids if int(a["probes"][i]["c"])==c]
            pair([int(a["probes"][i]["cost"]) for i in grp],[int(a["conditional"][i]["cost"]) for i in grp],
                 grp,f"by C={c}")
        print()


mode,*args=sys.argv[1:]
paths=[Path(x).resolve() for x in args]
if mode=="run": run(*paths)
elif mode=="analyze": analyze(*paths)
else: raise ValueError(mode)
