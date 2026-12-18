"""Audit immutable CSV/report receipts only. This does not score an output."""
from pathlib import Path
import csv
import hashlib
import json

root=Path(__file__).resolve().parent
def read_csv(name):
    with (root/name).open(newline="") as f:
        a=list(csv.DictReader(f))
    assert [x["file"] for x in a]==[f"{i:04d}" for i in range(8)]
    return [{k:int(v) if k not in {"file","input_sha"} and not k.endswith("_sha") and not k.startswith("tape_sha_") and not k.startswith("official_receipt_sha_") else v for k,v in row.items()} for row in a]
multi=read_csv("v15-multicut-old8.csv")
single=read_csv("v15-separator-splice-old8.csv")
for m,s in zip(multi,single,strict=True):
    for key in ("file","d","input_sha","old_tape0_sha","old_tape1_sha",
                "old_better_score","official_score_projection","tape_sha_projection"):
        assert m[key]==s[key],(m["file"],key)
    for key in ("projection","skeleton","strict","repair"):
        value=m[f"official_score_{key}"]
        receipt=f"Score = {value}\n".encode()
        assert hashlib.sha256(receipt).hexdigest()==m[f"official_receipt_sha_{key}"]
    assert m["legal0"]+m["cap0"]==2*m["cut_count"]
    assert m["legal1"]+m["cap1"]==2*m["cut_count"]
    for name in ("strict","repair"):
        assert max(m["official_score_projection"],m["official_score_skeleton"])==m[f"official_score_{name}"]
    for name in ("strict","repair","combined"):
        assert s["official_score_projection"]==s[f"official_score_{name}"]
m=json.loads((root/"MULTICUT_SUMMARY.json").read_text())
s=json.loads((root/"SEPARATOR_SUMMARY.json").read_text())
cuts=sum(x["cut_count"] for x in multi)
caps=sum(x["cap0"]+x["cap1"] for x in multi)
legal=sum(x["legal0"]+x["legal1"] for x in multi)
strict=sum(x["strict0"]+x["strict1"] for x in multi)
false=sum(x["false_stock_win0"]+x["false_stock_win1"] for x in multi)
assert (cuts,4*cuts,legal,caps,strict,false)==(257,1028,689,339,0,86)
assert m["official_independent"]==s["valid_official_independent"]==32
assert m["repair"]["gain_strong"]==0
orig=sum(x["old_better_score"] for x in multi)
proj=sum(x["official_score_projection"] for x in multi)
assert (orig,proj)==(7047425,7047450)
assert sum(x["regions"] for x in single)==31 and sum(x["repair_checks"] for x in single)==62
assert m["preregistered_plan"]==hashlib.sha256((root/"MULTICUT_PREREG.sha256").read_bytes()).hexdigest()
assert s["plan"]==hashlib.sha256((root/"SEPARATOR_PREREG.sha256").read_bytes()).hexdigest()
print(f"8 previously used input identities, 16 original tape identities, two 32-row official+independent audits; {orig} → {proj} by projection; splice delta 0. {false} invalid separate-stock promotions in {legal} repaired profiles.")
