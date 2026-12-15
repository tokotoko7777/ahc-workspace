#!/usr/bin/env python3
from collections import defaultdict
from pathlib import Path
from statistics import mean, median
import csv
import sys

names=('file','seed')
def load(file):
    rows=defaultdict(dict)
    for x in csv.DictReader(Path(file).open()):
        rows[tuple(x[y] for y in names)][x["arm"]]=x
    assert rows and all(set(z)==set(next(iter(rows.values()))) for z in rows.values())
    return rows

def cnt(a,field):
    return sum(int(x[field] or 0) for x in a)

def compare(x,y,rows):
    a,b=[p[x] for p in rows],[p[y] for p in rows]
    nt,mt=cnt(a,"turns"),cnt(b,"turns")
    delta=[int(q["turns"])-int(p["turns"]) for p,q in zip(a,b,strict=True)]
    wins,ties,loss=sum(d<0 for d in delta),sum(d==0 for d in delta),sum(d>0 for d in delta)
    ii=delta.index(max(delta))
    print(f"{x} -> {y}: {nt:,} -> {mt:,} ({mt/nt-1:+.5%}) {wins}W {ties}T {loss}L "
          f"medianDiff={median(delta):g} minDiff={min(delta)} maxDiff={max(delta)} worstCase={a[ii]['file']} seed={a[ii]['seed']}")
    return wins,ties,loss

tot,ma=0,0
for path in sys.argv[1:]:
    name=Path(path).stem
    m=load(path)
    n=len(m)
    rows=list(m.values())
    arms=list(rows[0])
    tot+=n*len(arms)
    print(f"[{name}] {n} inputs, {n*len(arms)} exact outputs")
    for label in sorted(arms):
        rr=[r[label] for r in rows]
        elapsed=[float(z["wall_s"]) for z in rr]
        ma=max(ma,max(elapsed))
        print(f"  {label}: turns={cnt(rr,'turns'):,} score={cnt(rr,'score'):,} "
            f"meanTurns={cnt(rr,'turns')/n:.4f} medianWall={median(elapsed):.7f}s "
            f"maxWall={max(elapsed):.7f}s toggles={cnt(rr,'toggles'):,} slides={cnt(rr,'slides'):,} "
            f"checks={cnt(rr,'checks') or cnt(rr,'old_checks'):,} wideFull={cnt(rr,'wide_completed')} "
            f"searched={cnt(rr,'windows')} accepted={cnt(rr,'windows_accepted')} "
            f"expanded={cnt(rr,'expanded'):,} workStops={cnt(rr,'work_cap')} "
            f"clockStops={cnt(rr,'time_cap')} savedInPatches={cnt(rr,'saved_by_windows')}")
    if {"reference","warm"}<=set(arms):
        assert all(r["reference"]["output_sha"]==r["warm"]["output_sha"] for r in rows)
        assert all(r["reference"]["old_checks"]==r["warm"]["checks"] for r in rows)
        print(f"  byte-identical width8 / fixed effort speedup "
              f"{sum(float(r['reference']['wall_s']) for r in rows)/sum(float(r['warm']['wall_s']) for r in rows):.5f}x")
    if {"warm","patch"}<=set(arms): assert compare("warm","patch",rows)[2]==0
    if {"warm","wide"}<=set(arms): compare("warm","wide",rows)
    if {"wide","patch"}<=set(arms): compare("wide","patch",rows)
    if {"wide","hybrid"}<=set(arms): compare("wide","hybrid",rows)
    if {"warm","hybrid"}<=set(arms): compare("warm","hybrid",rows)
    if {"reference","hybrid"}<=set(arms) and "warm" not in arms: compare("reference","hybrid",rows)
print(f"Total independently/officially verified outputs={tot}, maxTime={ma:.7f}s.")
