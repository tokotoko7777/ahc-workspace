#!/usr/bin/env python3
"""Read only published AHC030 strict-35 accounting CSVs, not case inputs."""
import csv
from decimal import Decimal, ROUND_HALF_UP
import hashlib
import io
import json
from pathlib import Path
import sys

if len(sys.argv)!=2:
 raise SystemExit("usage: account_ahc030_saved_metadata.py PATH_TO_AHC030_EXACT_COMPONENT_JOIN")
root=Path(sys.argv[1])
pins={name.removeprefix("./"):hh for hh,name in (line.split("  ",1)
      for line in (root/"SHA256SUMS").read_text().splitlines() if "  " in line)}
def verified(name):
 raw=(root/name).read_bytes()
 assert hashlib.sha256(raw).hexdigest()==pins[name]
 return raw.decode("utf-8")
rows=[]
seen=set()
for j in range(0,3000,150):
 text=verified(f"results/authentic/cases-{j:04}.csv")
 a=list(csv.DictReader(io.StringIO(text)))
 assert len(a)==150
 for z in a:
  i=z["file"]
  assert i not in seen
  seen.add(i)
  row={k:int(z[k]) for k in ("N","M")}
  for case in ("candidate","prior"):
   r={k:int(z[case+"_"+k]) for k in ("drills","wrong","guesses","surveys")}
   r["cost"]=Decimal(z[case+"_cost"])
   # Check published cost accounting vs successful score's 1/N floor.
   r["absolute"]=int((10**6*max(r["cost"],Decimal(1)/row["N"])).to_integral_value(rounding=ROUND_HALF_UP))
   assert r["guesses"]==r["wrong"]+1
   r["survey_charge"]=r["cost"]-r["drills"]-r["wrong"]
   assert r["survey_charge"]>=Decimal("-1e-7")
   assert r["surveys"] or r["survey_charge"].copy_abs()<=Decimal("1e-7") or r["cost"]<=Decimal(1)/row["N"]+Decimal("1e-7")
   row[case]=r
  row["D"]=row["candidate"]["absolute"]-row["prior"]["absolute"]
  rows.append(row)
assert len(rows)==3000
s=json.loads(verified("results/authentic/summary.json"))
assert sum(z["candidate"]["absolute"] for z in rows)==s["arms"]["candidate"]["absolute"]
assert sum(z["prior"]["absolute"] for z in rows)==s["arms"]["prior"]["absolute"]

def count(a):
 o={"n":len(a),"absolute_wtl":[sum(x["D"]<0 for x in a),sum(x["D"]==0 for x in a),sum(x["D"]>0 for x in a)],
    "cost_delta_unrounded":str(sum(x["candidate"]["cost"]-x["prior"]["cost"] for x in a)),
    "drills_delta":sum(x["candidate"]["drills"]-x["prior"]["drills"] for x in a),
    "failed_answers_delta":sum(x["candidate"]["wrong"]-x["prior"]["wrong"] for x in a),
    "survey_charge_delta_unrounded":str(sum(x["candidate"]["survey_charge"]-x["prior"]["survey_charge"] for x in a)),
    "rows_with_increased_drills":sum(x["candidate"]["drills"]>x["prior"]["drills"] for x in a),
    "current_rows_without_surveys":sum(x["candidate"]["surveys"]==0 for x in a)}
 return o

print(json.dumps({"metadata_sha_verified":20,"all":count(rows),
                  "M_ge_8":count([x for x in rows if x["M"]>=8]),
                  "strict35_lost":count([x for x in rows if x["D"]>0]),
                  "strict35_lost_M_ge_8":count([x for x in rows if x["D"]>0 and x["M"]>=8])},indent=2,ensure_ascii=False))
