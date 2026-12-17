"""Verify public generation against the official numeric case list + previous artifact."""
import argparse,csv,hashlib
from pathlib import Path
p=argparse.ArgumentParser()
for a in ("public","prior","gen","inputs"):p.add_argument(a,type=Path)
a=p.parse_args()
assert hashlib.sha256(a.public.read_bytes()).hexdigest()=="aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2"
old={}
for f in a.prior.glob("cases-*.csv"):
    for r in csv.DictReader(f.open()):
        key=r['file'];assert key not in old
        old[key]=r
pub=list(csv.DictReader(a.public.open()))
gen=list(csv.DictReader(a.gen.open()))
assert len(pub)==len(gen)==len(old)==3000
for i,(r,q) in enumerate(zip(gen,pub,strict=True)):
    k=f"{i:04}";assert r["file"]==q["file"]==k and r["seed"]==q["seed"]==old[k]["seed"]
    for x in ("M","Q","L","W"):
        assert r[x]==q[x]==old[k][x.lower()]
    data=(a.inputs/(k+'.txt')).read_bytes()
    assert hashlib.sha256(data).hexdigest()==old[k]["input_sha"]
print("Authentic case/source identity: 3,000/3,000 metadata and previous input SHA verified.",flush=True)
