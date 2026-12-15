#!/usr/bin/env python3
"""Frozen historical AHC054 audit; no adaptive tuning on these public cases."""
from __future__ import annotations
import argparse,csv,hashlib,json,os,queue,statistics,subprocess,time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
from bench import checked

CASE_COUNT=3000
EXPECTED_CASES="555b0ef6eb7e45a3891785545cdb7ab22e9d2bc0f60f386d205d84e4d85814e4"
SHA={
 "seeds":"f46e04db0ec8f80d641bbc8e166b1d2f4050a340b356acea1adce1a41a0a7fc8",
 "inputs":"12a79763705f3118ee2f2ce80c50a6f0a3569e89b251f98b173bc338048d3ba9",
 "scores":"50617ebf3ae1d3a70dd27b4c712e61d72543b6a58ba7816e2fee6039dade0293",
 "ranks":"9d22189b6e5c921e80fe72326befa30ec99c1003abdaf4c96f3b6f678ccd8e7b",
}
WINNER,WINNER_SCORE="saharan",2409003089874

def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def load_table(path):
    with path.open(newline="") as stream:
        rd=csv.reader(stream)
        assert next(rd)==["max","1000000000","https://img.atcoder.jp/ahc054/YDAxDRZr_v2.html"]
        return {user:list(map(int,cells)) for user,*cells in rd}

def relative(row,maxima):
    return sum((2*10**9*x+m)//(2*m) for x,m in zip(row,maxima,strict=True) if x>0)

def preflight(a,work):
    for k,h in SHA.items():assert sha(getattr(a,k))==h,k
    r=json.loads(a.ranks.read_text(encoding="utf8"))
    assert next(u["UserScreenName"] for u in r if u["Place"]==1)==WINNER
    with a.inputs.open() as f:rows=list(csv.DictReader(f))
    assert len(rows)==CASE_COUNT
    assert [r["file"] for r in rows]==[f"{i:04}" for i in range(CASE_COUNT)]
    assert [r["seed"] for r in rows]==a.seeds.read_text().splitlines()
    assert len({r["seed"] for r in rows})==CASE_COUNT
    inp=work/"inputs"
    if not inp.exists():subprocess.run([a.gen,a.seeds,"-d",inp],check=True)
    paths=[inp/(r["file"]+".txt") for r in rows]
    m=hashlib.sha256()
    for path,row in zip(paths,rows,strict=True):
        data=path.read_bytes()
        n,k=int(data.split()[0]),sum(x.count(b"T") for x in data.splitlines()[1:1+int(data.split()[0])])
        assert (n,k)==(int(row["N"]),int(row["K"])),path
        m.update(data)
    ordered_digest=m.hexdigest()
    assert ordered_digest==EXPECTED_CASES,ordered_digest
    table=load_table(a.scores)
    assert len(table)==1190 and all(len(a)==CASE_COUNT for a in table.values())
    maxima=list(map(max,zip(*table.values(),strict=True)))
    assert min(maxima)>0
    historical={name:relative(row,maxima) for name,row in table.items()}
    assert max(historical,key=historical.get)==WINNER and historical[WINNER]==WINNER_SCORE
    result=dict(cases=CASE_COUNT,ordered_case_digest=ordered_digest,source_sha256=SHA,
                generator_sha256=sha(a.gen),tester_sha256=sha(a.tester),historical_winner=WINNER,
                historical_winner_unchanged_maxima=WINNER_SCORE,archived_users=len(table))
    (work/"identity.json").write_text(json.dumps(result,indent=2)+"\n")
    print(json.dumps(result),flush=True)
    return paths,table,maxima,result

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for k in ("gen","tester","replay","seeds","inputs","scores","ranks","work"):
        ap.add_argument(k,type=lambda x:Path(x).resolve())
    ap.add_argument("--prepare-only",action="store_true")
    ap.add_argument("--binary",type=lambda x:Path(x).resolve())
    ap.add_argument("--source",type=lambda x:Path(x).resolve())
    ap.add_argument("--cores",default="")
    ap.add_argument("--sample-step",type=int,default=0)
    a=ap.parse_args()
    a.work.mkdir(parents=True,exist_ok=True)
    paths,table,maxima,identity=preflight(a,a.work)
    if a.prepare_only:return
    assert a.binary and a.source
    ident=identity|dict(binary_sha256=sha(a.binary),source_sha256_frozen=sha(a.source))
    output=a.work/"checked.csv"
    columns=["file","score","planted","path","actions","redraws","tester_wall_seconds"]
    result={}
    if output.exists():
        with output.open() as f:
            assert next(csv.reader(f))==columns
        try:expect=json.loads((a.work/"frozen.json").read_text())
        except FileNotFoundError:raise AssertionError("cannot resume unbound result")
        assert expect==ident
        with output.open() as f:
            for row in csv.reader(f):
                if row==columns:continue
                key=int(row[0]);assert key not in result;result[key]=row
    else:(a.work/"frozen.json").write_text(json.dumps(ident,indent=2)+"\n")
    cores=[int(c) for c in a.cores.split(",") if c]
    picks=[i for i in (range(0,len(paths),a.sample_step) if a.sample_step else range(len(paths))) if i not in result]
    started=time.monotonic()
    def one(i,core):
        prefix=["taskset","-c",str(core)] if core is not None else []
        temp=a.work/f"{i:04}.partial-out"
        try:
            d=checked(a.tester,a.replay,paths[i],a.binary,temp,prefix=prefix,assert_wall=False)
            return [f"{i:04}",*d[2:8]]
        finally:temp.unlink(missing_ok=True)
    available=queue.Queue()
    for c in cores or [None]:available.put(c)
    def task(i):
        t=available.get()
        try:return one(i,t)
        finally:available.put(t)
    with output.open("a",newline="") as csvout:
        w=csv.writer(csvout,lineterminator="\n")
        if not result:w.writerow(columns)
        with ThreadPoolExecutor(max_workers=max(1,len(cores))) as pool:
            pending={pool.submit(task,i):i for i in picks}
            for f in as_completed(pending):
                row=f.result();key=pending[f];result[key]=row
                w.writerow(row);csvout.flush()
                if len(result)%100==0:print(f"{len(result)}/{len(paths)} joined in {time.monotonic()-started:.1f}s",flush=True)
    ordered=[result[i] for i in sorted(result)]
    (a.work/"ordered.csv").write_text(",".join(columns)+"\n"+"".join(",".join(map(str,r))+"\n" for r in ordered))
    samples=[(float(r[-1]),int(r[0])) for r in ordered]
    times=[t for t,_ in samples]
    summary=ident|dict(processed=len(ordered),local_max_wall=max(times),local_median_wall=statistics.median(times),
        local_over_two_seconds=sum(t>=2 for t in times),largest_test_times=sorted(samples,reverse=True)[:20],cores=cores,
        batch_wall_seconds=time.monotonic()-started)
    if len(ordered)==len(paths):
        # The local tool's measured work includes the -1 continuation excluded
        # by the online limit. Disallow any unreviewed two-second benchmark tail.
        assert summary["local_over_two_seconds"]==0,summary
        raw=[int(r[1]) for r in ordered]; joint=[max(m,x) for m,x in zip(maxima,raw,strict=True)]
        historical={name:relative(row,joint) for name,row in table.items()}
        cand=relative(raw,joint);best=max(historical,key=historical.get)
        summary|=dict(absolute_total=sum(raw),new_case_maxima=sum(x>m for x,m in zip(raw,maxima,strict=True)),
          own_fixed=relative(raw,maxima),own_combined=cand,winner_combined=historical[WINNER],
          strongest_archived_combined=historical[best],strongest_archived_user=best,
          candidate_rank=1+sum(s>cand for s in historical.values()),ties=sum(s==cand for s in historical.values()),
          strictly_beats_winner=cand>historical[best],gap_to_best=historical[best]-cand)
    (a.work/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary),flush=True)
if __name__=="__main__":main()
