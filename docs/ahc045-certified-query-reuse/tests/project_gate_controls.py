"""Select the five predeclared arms without changing the raw six-arm result."""
import csv,sys
from pathlib import Path
root=Path(sys.argv[1]).resolve()
dst=Path(sys.argv[2]).resolve()
arms={"candidate","old","stronger_single","single_budget","shadow"}
dst.mkdir(parents=True,exist_ok=True)
if not (dst/"dev").is_symlink():(dst/"dev").symlink_to(root/"dev",target_is_directory=True)
assert (dst/"dev").resolve()==root/"dev"
(dst/"results").mkdir(exist_ok=True)
for split,expect in (("nat",60),("mid",14),("dense",16),("narrow",12)):
    f=root/"results"/f"hold_{split}.csv"
    data=csv.DictReader(f.open())
    rows=list(data)
    assert len(rows)==6*expect
    assert {r["arm"] for r in rows}==arms|{"tape"}
    assert len({(r['arm'],r['seed']) for r in rows})==len(rows)
    out=dst/"results"/f.name
    with out.open("w") as fp:
        w=csv.DictWriter(fp,fieldnames=data.fieldnames,lineterminator="\n")
        w.writeheader();w.writerows(r for r in rows if r["arm"] in arms)
