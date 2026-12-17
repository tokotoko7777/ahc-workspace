#!/usr/bin/env python3
"""Generate the frozen AHC022 unused-v1 inputs. Only official gen and public L,N,S."""
import argparse
import csv
import hashlib
import json
import subprocess
from collections import Counter
from pathlib import Path
from tempfile import TemporaryDirectory

KEY = "ahc022-green-dipole-20261217/unused-v1"
SYSTEM_SHA = "2154215b63e063812cf2bb0ee2370c5193ae4682a3f7ce260e82a52a07663206"
DIST_SHA = "6d506216aa5bad159f167e2535293b4e5ec8e1073b64449d30b66b460ebf6da0"
CARGO_SHA = "3de3b7f46aa7d483901dd2c6bd45f053f345baf85730e7dcb50d2656a9c59bbf"
LIMIT, BATCH = 1024, 64

def sha(b):
    return hashlib.sha256(b).hexdigest()

def words(p):
    return {int(r.split()[0]) for r in p.read_text().splitlines() if r.strip()}

def col(p):
    with p.open(newline="") as f:
        return {int(r["seed"]) for r in csv.DictReader(f)}

def writecsv(path, fields, rows):
    with path.open("x", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(fields)
        w.writerows(rows)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("recovery", type=Path)
    p.add_argument("extra_prior", type=Path, help="296-line seed-only prior exclusion")
    p.add_argument("out", type=Path)
    a = p.parse_args()
    d, out = a.recovery.resolve(), a.out.resolve()
    tools = d / "official/tools"
    gen = tools / "target/release/gen"
    sys, dist = d / "official-system-seeds.txt", tools / "seeds.txt"
    assert sha(sys.read_bytes()) == SYSTEM_SHA and sha(dist.read_bytes()) == DIST_SHA
    assert sha((tools / "Cargo.lock").read_bytes()) == CARGO_SHA
    assert len(words(sys)) == 3000 and len(words(dist)) == 100
    pp = sorted(d.glob("publication/seeds/*.csv"))
    assert [x.stem for x in pp] == ["dev", "extra", "hold", "pilot", "stress", "work"]
    pp += [d / "layout-diagnostic/manifest.csv"]
    prior = set().union(*(col(x) for x in pp))
    assert len(prior) == 197 and len(words(a.extra_prior)) == 296
    exclude = words(sys) | words(dist) | prior | words(a.extra_prior)
    assert all(0 <= n < 2**64 for n in exclude)
    assert len(exclude) == 3593  # all groups disjoint, internally deduplicated
    consumed = set(exclude)
    audit = []
    out.mkdir(parents=False, exist_ok=False)

    def next_seed(split, s, k):
        label = f"{KEY}/{split}/{s}/{k}"
        seed = int.from_bytes(hashlib.sha256(label.encode()).digest()[:8], "big")
        if seed in consumed:
            audit.append((split, s, k, seed, "", "", "excluded-or-repeated"))
            return None
        consumed.add(seed)
        return (k, seed, s)

    def generate(req):
        if not req:
            return []
        with TemporaryDirectory(prefix=".gen-", dir=out) as tmp:
            work = Path(tmp)
            seeds = work / "seeds.txt"
            seeds.write_text("".join(f"{seed} 0 0 {s}\n" for k,seed,s in req))
            subprocess.run([gen,seeds],cwd=work,check=True)
            got=[]
            for i,(k,seed,s) in enumerate(req):
                path=work / "in" / f"{i:04d}.txt"
                with path.open("rb") as f:
                    l,n,actual = map(int,f.readline().split())
                assert actual==s and 10<=l<=50 and 60<=n<=100
                got.append((k,seed,s,l,n))
            return got

    def unfiltered(split,s,count):
        req=[]
        for k in range(LIMIT):
            row=next_seed(split,s,k)
            if row is not None:
                req.append(row)
                if len(req)==count:
                    break
        assert len(req)==count, (split,s)
        rows=[]
        for k,seed,s,l,n in generate(req):
            audit.append((split,s,k,seed,l,n,"selected"))
            rows.append((split,"public-unfiltered",k,seed,s,l,n))
        return rows

    def stress(s):
        picks={"dense":[], "large":[]}
        goal={"dense":4, "large":2}
        for first in range(0,LIMIT,BATCH):
            req=[r for k in range(first,first+BATCH)
                 if (r:=next_seed("stress",s,k)) is not None]
            for k,seed,s,l,n in generate(req):
                group=("dense" if n>=95 and l<=14 else
                       "large" if n>=95 and l>=45 else "")
                use=bool(group and len(picks[group])<goal[group])
                if use:
                    picks[group].append(("stress",group,k,seed,s,l,n))
                audit.append(("stress",s,k,seed,l,n,"selected" if use else
                              "quota-full" if group else "outside-strata"))
            if all(len(picks[g])==goal[g] for g in goal):
                break
        assert all(len(picks[g])==goal[g] for g in goal), (s,picks)
        return picks["dense"]+picks["large"]

    selected=[r for x in range(10,31) for r in unfiltered("natural",x*x,3)]
    selected += [r for s in (625,729,841,900) for r in stress(s)]
    selected += [r for s in (1,4,16,36,64,81) for r in unfiltered("low",s,1)]
    assert Counter(r[0] for r in selected)=={"natural":63,"stress":24,"low":6}
    assert len({r[3] for r in selected})==93 and not ({r[3] for r in selected}&exclude)

    seeds = out / "seeds.txt"
    seeds.write_text("".join(f"{seed} 0 0 {s}\n" for _,_,_,seed,s,_,_ in selected))
    subprocess.run([gen,seeds],cwd=out,check=True)
    header=["file","cohort","stratum","counter","seed","L","N","S","input_sha256","public_sha256"]
    rows=[]
    for i,(split,group,k,seed,s,l,n) in enumerate(selected):
        fn=f"{i:04d}"
        raw=(out/"in"/f"{fn}.txt").read_bytes()
        ls=raw.splitlines(keepends=True)
        assert tuple(map(int,ls[0].split()))==(l,n,s)
        rows.append([fn,split,group,k,seed,l,n,s,sha(raw),sha(b"".join(ls[:n+1]))])
    assert len({r[8] for r in rows})==len({r[9] for r in rows})==93
    writecsv(out/"manifest.csv",header,rows)
    for split in ("natural","stress","low"):
        writecsv(out/f"{split}.csv",header,[r for r in rows if r[1]==split])
    writecsv(out/"selection.csv",["cohort","S","counter","seed","L","N","disposition"],audit)
    (out/"exclusions.txt").write_text("".join(f"{s}\n" for s in sorted(exclude)))
    sources = {"system":sys,"distribution":dist,"extra":a.extra_prior,
               **{v.relative_to(d).as_posix():v for v in pp}}
    info=dict(key=KEY,cap=LIMIT,batch=BATCH,exclusions=len(exclude),
              sources={k:sha(v.read_bytes()) for k,v in sources.items()},
              generator=sha(gen.read_bytes()), cargo_lock=CARGO_SHA,
              generator_source={v.relative_to(tools).as_posix():sha(v.read_bytes())
                                for v in (tools/"src/lib.rs",tools/"src/bin/gen.rs")},
              selector=sha(Path(__file__).read_bytes()), case_counts=Counter(r[1] for r in rows))
    (out/"provenance.json").write_text(json.dumps(info,sort_keys=True,indent=2)+"\n")
    frozen=sorted([*out.glob("*.csv"),*out.glob("*.txt"),out/"provenance.json",
                   *(out/"in").glob("*.txt")])
    (out/"SHA256SUMS").write_text("".join(
        f"{sha(v.read_bytes())}  {v.relative_to(out).as_posix()}\n" for v in frozen))
    print("manifest",sha((out/"manifest.csv").read_bytes()),"seed-list",
          sha(seeds.read_bytes()),"bundle",sha((out/"SHA256SUMS").read_bytes()))

if __name__ == "__main__":
    main()
