"""Estimate true-hardness priors on legacy route transcripts of TRAIN only."""
import csv
from collections import defaultdict
from pathlib import Path
import sys
from validate import rows,load_case,official,replay,tdiv

PINS=(3,8,15,25,40,65,100,150,200,250,300,350,400,450,500,550,600,650,
      700,750,800,850,900,935,960,978,988,994,998)


def cgroup(c): return 0 if c<=4 else 1 if c<=32 else 2


tester, solver, casedir, csvpath, incpath=(Path(x).resolve() for x in sys.argv[1:])
groups=defaultdict(list)
total=0
with csvpath.open("w",newline="") as f:
    wr=csv.writer(f,lineterminator="\n")
    wr.writerow(("seed","c","paid","kind","band","center","scale","hard",
                 "actual_cost","commands","cell"))
    for row in rows(casedir/"cases.csv"):
        if row["split"]!="train": continue
        raw=load_case(casedir,row)
        out,cost,_=official(tester,solver,raw)
        L=replay(raw,out,True)
        assert cost==L.cost and L.c==int(row["c"])
        for cell,e in L.episodes.items():
            c,paid,kind,band,center,scale,truth,energy,commands=e
            assert paid<truth and energy and commands
            if not paid: # use uncensored and condition on paid in the actual DP
                z=tdiv((truth-center)*256,scale)
                for g,b in ((cgroup(c),band),(3,band),(cgroup(c),5),(3,5)):
                    groups[kind,g,b].append(z)
                total+=1
            wr.writerow((row["seed"],*e,cell))

cache={}
for key,v in groups.items():
    s=sorted(v)
    cache[key]=[s[(len(s)-1)*p//1000] for p in PINS]
lines=["// Calibrated only on fixed official-generated TRAIN legacy route transcripts.",
       f"// {total} uncensored opens, back off at <128 observations.",
       "constexpr int NPIN="+str(len(PINS))+";",
       "constexpr int pin[NPIN]={"+",".join(map(str,PINS))+"};",
       "constexpr int quantile[3][4][5][NPIN]={"]
for g in range(3):
    lines.append("  {")
    for k in range(4):
        lines.append("    {")
        for b in range(5):
            opts=((k,g,b),(k,3,b),(k,g,5),(k,3,5))
            key=next((u for u in opts if len(groups[u])>=128),None)
            if key is None: key=max(opts,key=lambda u:len(groups[u]))
            assert groups[key]
            lines.append("      {"+",".join(map(str,cache[key]))+"}, // n="+str(len(groups[key])))
        lines.append("    },")
    lines.append("  },")
lines.append("};")
incpath.write_text("\n".join(lines)+"\n")
print("calibration openings:",total,flush=True)
