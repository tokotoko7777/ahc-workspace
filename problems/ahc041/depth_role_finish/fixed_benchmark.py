#!/usr/bin/env python3
"""Fixed start, compare exact full rescans and dirty-heap variant; then official score."""
import csv,pathlib,re,subprocess,sys
from benchmark import replay
tool,run=map(lambda x:pathlib.Path(x).resolve(),sys.argv[1:3])
cpu=sys.argv[3] if len(sys.argv)>3 else "none"
pin=[] if cpu=="none" else ["taskset","-c",cpu]
inputs=run/"dev_v1"
frozen=pathlib.Path(sys.argv[4]).resolve() if len(sys.argv)>4 else None
fin=run/"fixed_post"
out=run/"fixed"
out.mkdir(exist_ok=True)
print("file,seed,base,score,pairs,slow_evals,fast_evals,accepted,gain,both,requires,hash,slow_s,fast_s",flush=True)
seeds=dict([(r["file"],r["seed"]) for r in csv.DictReader((inputs/"results.csv").open())])
for k,source in enumerate(sorted((inputs/"inputs").glob("*.txt"))):
    seed=seeds[source.stem]
    base=(frozen/f"{source.stem}.out") if frozen is not None else (inputs/f"{source.stem}-dev_old.out")
    P={};M={}
    args=[("slow",["rescan"]),("fast",[])]
    for arm,opts in args if k%2==0 else args[::-1]:
        p=subprocess.run(pin+[str(fin),str(base)]+opts,input=source.read_bytes(),capture_output=True,check=True)
        P[arm]=p;M[arm]=p.stderr.decode().strip().split(",")
    a=M["slow"];b=M["fast"]
    assert a[:3]==b[:3] and a[4:9]==b[4:9] and P["fast"].stdout==P["slow"].stdout
    dest=out/f"{source.stem}.out"
    dest.write_bytes(P["fast"].stdout)
    score,_,_,_=replay(source.read_bytes(),dest.read_bytes())
    want=int(re.fullmatch(r"Score = (\d+)\s*",subprocess.check_output(pin+[str(tool/"vis"),str(source),str(dest)],cwd=out,text=True))[1])
    assert want==score==int(b[1])
    print(",".join([source.stem,seed,*a[:4],b[3],*a[4:9],a[9],b[9]]),flush=True)
