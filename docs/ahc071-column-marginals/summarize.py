#!/usr/bin/env python3
import csv,statistics,sys
from collections import defaultdict
data=defaultdict(dict)
for f in sys.argv[2:]:
    for p in csv.DictReader(open(f)):
        data[p["arm"]][p["seed"]]=p
ctrl=data[sys.argv[1]]
for name,v in data.items():
    ds=[int(r["score"])-int(ctrl[s]["score"]) for s,r in v.items() if s in ctrl]
    wall=[float(x["wall"]) for x in v.values()]
    print(name,len(v),"score",sum(int(r["score"]) for r in v.values()),"cost",sum(int(r["cost"]) for r in v.values()),
        "wins/ties/loss",sum(z>0 for z in ds),sum(z==0 for z in ds),sum(z<0 for z in ds),"delta",sum(ds),
        "min_delta",min(ds),"max_delta",max(ds),"wall",statistics.median(wall),max(wall))
    print("  "+str({k:statistics.median(float(x[k]) for x in v.values()) for k in
          ("beams","initial","rebuilds","strips","solved","strict","window_gain","strip_nodes") if all(x[k] for x in v.values())}))

