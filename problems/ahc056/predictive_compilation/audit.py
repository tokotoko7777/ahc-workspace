#!/usr/bin/env python3
"""AHC056's public 2,000-case audit: frozen binaries, shared per-case minimum."""
from __future__ import annotations
import argparse,csv,hashlib,json,statistics,subprocess,time,queue
from concurrent.futures import ThreadPoolExecutor,as_completed
from pathlib import Path
from bench import evaluate

EXPECTED={
 "seeds":"c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130",
 "inputs":"b28ae9fe0cc4042e2c8ab6de33107e238d956fd58f803c979d49f526604886c1",
 "scores":"1d27cbb3f26e08ec3ec8f81c2c63dae7bc7ff0a2b66945d3412591a3185c0116",
 "ranks":"0c0727689eba2e4ee5b033ff4bc37bfe5ce5e5729f3aa0a9d838b7a2f313058a",
}
WINNER="saharan";WINNER_POINTS=1899994171242;N=2000
COL=("file","arm","score","colors","states","rules","steps","trace","solver_seconds")

def sha(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def relative(raw,minimum):
    return sum((2*10**9*m+x)//(2*x) for x,m in zip(raw,minimum,strict=True) if x>0)

def preflight(a):
    for k,v in EXPECTED.items():assert sha(getattr(a,k))==v,k
    ranked=json.loads(a.ranks.read_text())
    assert next(r["UserScreenName"] for r in ranked if r["Place"]==1)==WINNER
    published=list(csv.DictReader(a.inputs.open()))
    assert len(published)==N
    assert [r["file"] for r in published]==[f"{i:04}" for i in range(N)]
    assert [r["seed"] for r in published]==a.seeds.read_text().splitlines()
    assert len({r["seed"] for r in published})==N
    inputdir=a.work/"inputs"
    caught=a.work/"regenerated.csv"
    if not inputdir.exists() or not caught.exists():
        z=subprocess.run([a.gen,a.seeds,"-d",inputdir,"-v"],check=True,capture_output=True,text=True)
        caught.write_text(z.stdout)
    generated=list(csv.DictReader(caught.open()))
    assert generated==published
    paths=[inputdir/(r["file"]+".txt") for r in generated]
    h=hashlib.sha256()
    for f,r in zip(paths,generated,strict=True):
        b=f.read_bytes();h.update(b)
        assert list(map(int,b.splitlines()[0].split()))==[int(r[x]) for x in ("N","K","T")]
    with a.scores.open() as f:
        reader=csv.reader(f)
        assert next(reader)==["min","1000000000","https://img.atcoder.jp/ahc056/zUbWUSnS.html"]
        table={player:list(map(int,scores)) for player,*scores in reader}
    assert len(table)==1105 and all(len(r)==N for r in table.values())
    mv=[min(x for x in z if x>0) for z in zip(*table.values(),strict=True)]
    fixed={name:relative(row,mv) for name,row in table.items()}
    assert max(fixed,key=fixed.get)==WINNER and fixed[WINNER]==WINNER_POINTS
    ident=dict(ordered_case_sha256=h.hexdigest(),cases=N,sources_sha256=EXPECTED,
            generator_sha256=sha(a.gen),visualizer_sha256=sha(a.vis),historical_winner=WINNER,
            historical_winner_points=WINNER_POINTS,archived_rows=len(table),
            verified_metadata_fields=list(generated[0]))
    (a.work/"identity.json").write_text(json.dumps(ident,indent=2)+"\n")
    return paths,generated,table,mv,ident

def main():
    p=argparse.ArgumentParser()
    for k in ("gen","vis","seeds","inputs","scores","ranks","work"):
        p.add_argument(k,type=lambda x:Path(x).resolve())
    p.add_argument("--prepare-only",action="store_true")
    p.add_argument("--arm",action="append",default=[],help="name:path/to/binary:path/to/source")
    p.add_argument("--sample-step",type=int,default=0)
    p.add_argument("--cores",default="",help="distinct CPU IDs, one per independent case worker")
    p.add_argument("--recheck-cpu",type=int,default=7)
    a=p.parse_args()
    a.work.mkdir(parents=True,exist_ok=True)
    paths,metadata,table,mv,ident=preflight(a)
    print(json.dumps(ident),flush=True)
    if a.prepare_only:return
    assert a.arm
    arms={name:(Path(exe).resolve(),Path(src).resolve()) for name,exe,src in (v.split(":",2) for v in a.arm)}
    ident|=dict(arms={k:dict(binary_sha256=sha(exe),source_sha256=sha(src)) for k,(exe,src) in arms.items()})
    checked=a.work/"checked.csv";frozen=a.work/"frozen.json"
    done={}
    if checked.exists():
        assert json.loads(frozen.read_text())==ident
        with checked.open() as f:
            rd=csv.reader(f);assert tuple(next(rd))==COL
            for r in rd:
                key=int(r[0]),r[1];assert key not in done;done[key]=r
    else:frozen.write_text(json.dumps(ident,indent=2)+"\n")
    since=time.monotonic()
    cores=[int(x) for x in a.cores.split(",") if x]
    assert len(set(cores))==len(cores)
    free=queue.Queue()
    for j in cores or [None]:
        tag=a.work/f"worker-{j}"
        tag.mkdir(exist_ok=True)
        free.put((j,tag))
    def one(k,new_arms):
        cpu,tag=free.get()
        cmd=["taskset","-c",str(cpu)] if cpu is not None else []
        try:
            out=[]
            for label,(exe,_) in new_arms:
                r=evaluate(a.vis,exe,paths[k],tag/"solver.out",int(metadata[k]["X"]),prefix=cmd)
                out.append((label,[f"{k:04}",label,*r[:7]]))
            return k,out
        finally:free.put((cpu,tag))
    ids=[]
    for i in range(0,N,a.sample_step or 1):
        rr=list(arms.items())
        if i%2:rr.reverse()
        remain=[(label,bind) for label,bind in rr if (i,label) not in done]
        if remain:ids.append((i,remain))
    with checked.open("a",newline="") as out:
        w=csv.writer(out,lineterminator="\n")
        if not done:w.writerow(COL)
        bad=[]
        with ThreadPoolExecutor(max_workers=max(1,len(cores))) as pool:
            pending={pool.submit(one,i,remain):(i,remain) for i,remain in ids}
            for count,f in enumerate(as_completed(pending),1):
                try:
                    i,outputs=f.result()
                except (AssertionError,subprocess.SubprocessError) as e:
                    i,arms_left=pending[f]
                    bad.append((i,arms_left,type(e).__name__))
                    print(f"Isolated recheck queued for {i:04} ({type(e).__name__})",flush=True)
                    continue
                for label,row in outputs:
                    done[i,label]=row;w.writerow(row)
                out.flush()
                if count%100==0:print(f"{count}/{len(ids)} pairs, {time.monotonic()-since:.1f} seconds",flush=True)
        # Exceptional checks are not silently discarded. Any apparent mismatch
        # or slow run is rechecked on one pinned CPU, or the audit must fail.
        rerun=[]
        for i,arms_left,reason in bad:
            cpu=a.recheck_cpu
            tag=a.work/"serial-recheck";tag.mkdir(exist_ok=True)
            for label,(exe,_) in arms_left:
                r=evaluate(a.vis,exe,paths[i],tag/"solver.out",int(metadata[i]["X"]),
                           prefix=["taskset","-c",str(cpu)] if cpu is not None else [])
                row=[f"{i:04}",label,*r[:7]]
                done[i,label]=row;w.writerow(row);out.flush()
                rerun.append(dict(case=i,arm=label,initial_reason=reason,recheck_seconds=r[6]))
    with (a.work/"ordered.csv").open("w",newline="") as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(COL)
        for k in sorted(done):w.writerow(done[k])
    output={x:[done[i,x] for i in range(N) if (i,x) in done] for x in arms}
    data=ident|dict(batch_seconds=time.monotonic()-since,cores=cores,serial_rechecks=rerun,arms=ident["arms"])
    for name,rs in output.items():
        raw=[int(x[2]) for x in rs];elapsed=[float(x[-1]) for x in rs]
        data["arms"][name]|=dict(joined=len(rs),absolute_raw_total=sum(raw),raw_mean=statistics.mean(raw),
          max_wall=max(elapsed),median_wall=statistics.median(elapsed))
    if all(len(r)==N for r in output.values()):
        all_raw={k:[int(x[2]) for x in v] for k,v in output.items()}
        joint=[min(z) for z in zip(mv,*all_raw.values(),strict=True)]
        archive={name:relative(raw,joint) for name,raw in table.items()}
        first=max(archive,key=archive.get)
        data|=dict(winner_same_minimum=archive[WINNER],strongest_archived=first,
            strongest_archived_points=archive[first],joint_new_minima=sum(a<b for a,b in zip(joint,mv,strict=True)))
        for name,row in all_raw.items():
            points=relative(row,joint)
            own_min=[min(m,x) for m,x in zip(mv,row,strict=True)]
            independent={k:relative(raw,own_min) for k,raw in table.items()}
            alone=relative(row,own_min)
            data["arms"][name]|=dict(fixed_historical_minimum=relative(row,mv),shared_minimum_points=points,
                 shared_rank_against_archived=1+sum(v>points for v in archive.values()),
                 shared_ties=sum(v==points for v in archive.values()),beats_historical_first=points>archive[first],
                 independent_submission_points=alone,
                 independent_archived_max=max(independent.values()),
                 independent_rank=1+sum(y>alone for y in independent.values()),
                 new_minima=sum(x<m for m,x in zip(mv,row,strict=True)))
        if len(all_raw)==2:
            x,y=list(all_raw)
            data["paired"]=dict(arms=[x,y],
                first_better=sum(a<b for a,b in zip(all_raw[x],all_raw[y],strict=True)),
                same=sum(a==b for a,b in zip(all_raw[x],all_raw[y],strict=True)),
                second_better=sum(a>b for a,b in zip(all_raw[x],all_raw[y],strict=True)))
    (a.work/"summary.json").write_text(json.dumps(data,indent=2)+"\n")
    print(json.dumps(data),flush=True)

if __name__=="__main__":main()
