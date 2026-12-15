#!/usr/bin/env python3
"""Official gen/vis and independent parent-chain reconstruction."""
import argparse,csv,hashlib,io,pathlib,re,subprocess,time
SEEDS={"dev":(410202615,8),"holdout":(410204715,20),"bare":(410206815,4)}
FINISH="terminal_pairs terminal_evals terminal_moved terminal_gain terminal_both terminal_requires".split()
COUNTS="tree tree_valid tree_moved single single_valid single_moved pairs pair_moved pair_gain pair_both pair_requires".split()

def replay(text,out):
    a=list(map(int,text.split()))
    n,m,H=a[:3];w=a[3:3+n]
    assert len(a)==3+n+2*m+2*n
    graph=[set() for _ in range(n)]
    for u,v in zip(a[3+n:3+n+2*m:2],a[4+n:3+n+2*m:2],strict=True):
        graph[u].add(v);graph[v].add(u)
    p=list(map(int,out.split()))
    assert len(p)==n
    for v,u in enumerate(p):
        assert u==-1 or u in graph[v]
    result=[0]*(H+1);bydepth=[0]*(H+1)
    for v in range(n):
        seen=set();x=v
        while p[x]>=0:
            assert x not in seen and len(seen)<H
            seen.add(x);x=p[x]
        d=len(seen);result[d]+=1;bydepth[d]+=w[v]
    return 1+sum((d+1)*x for d,x in enumerate(bydepth)),result,bydepth,m

def main():
    pa=argparse.ArgumentParser(description=__doc__)
    pa.add_argument("tools",type=pathlib.Path);pa.add_argument("run",type=pathlib.Path)
    pa.add_argument("group",choices=SEEDS)
    pa.add_argument("--arms",required=True)
    pa.add_argument("--cpu",default="7")
    pa.add_argument("--published",type=pathlib.Path,required=True)
    pa.add_argument("--previous",type=pathlib.Path,action="append",default=[])
    args=pa.parse_args()
    start,num=SEEDS[args.group]
    seeds=set(range(start,start+num))
    forbidden=set(map(int,args.published.read_text().split()))
    for f in args.previous:forbidden|=set(map(int,f.read_text().split()))
    assert not seeds&forbidden
    tool=args.tools.resolve();target=args.run.resolve();g=target/args.group
    g.mkdir(exist_ok=True,parents=True)
    (g/"seeds.txt").write_text("".join(f"{i}\n" for i in sorted(seeds)))
    meta=subprocess.check_output([str(tool/"gen"),str(g/"seeds.txt"),"--dir",str(g/"inputs"),"--verbose"],stderr=subprocess.PIPE,text=True)
    arms=args.arms.split(",")
    fields="group file seed edges input_sha output_sha arm score model common common_hash time_prefix time_prefix_hash wall_s roots depth10 weight_at_10 depth_bins weight_bins".split()+COUNTS+FINISH
    pin=["taskset","-c",args.cpu] if args.cpu!="none" else []
    with (g/"results.csv").open("w",newline="") as f:
        writer=csv.DictWriter(f,fieldnames=fields);writer.writeheader()
        for ix,row in enumerate(csv.DictReader(io.StringIO(meta))):
            source=g/"inputs"/(row["file"]+".txt")
            text=source.read_bytes()
            common=set()
            for arm in arms[ix%len(arms):]+arms[:ix%len(arms)]:
                t=time.perf_counter()
                p=subprocess.run(pin+[str(target/arm)],input=text,capture_output=True,timeout=2.5,check=True)
                sec=time.perf_counter()-t
                assert sec<2.0,(arm,sec,row)
                path=g/f'{row["file"]}-{arm}.out'
                path.write_bytes(p.stdout)
                se=(g/f'{row["file"]}-{arm}.stderr');se.write_bytes(p.stderr)
                vis=subprocess.check_output(pin+[str(tool/"vis"),str(source),str(path)],cwd=g,text=True)
                of=re.fullmatch(r"Score = (\d+)\s*",vis)
                assert of and int(of[1])>0,(row,arm,vis)
                score,levels,depth_weight,edges=replay(text,p.stdout)
                assert int(of[1])==score,(row,arm,score,of[1])
                raw=re.search(rb"Model = (\d+)",p.stderr)
                model=int(raw[1]) if raw else None
                assert model is None or model==score
                warm=re.search(rb"common (\d+) (\d+)",p.stderr)
                warm_score=int(warm[1]) if warm else 0
                warm_hash=warm[2].decode() if warm else ""
                if warm:
                    common.add((warm_score,warm_hash));assert len(common)==1,(row,arm,common)
                    assert score>=warm_score
                count=re.search(rb"counts ([\d ]+)",p.stderr)
                c=dict(zip(COUNTS,map(int,count[1].split()),strict=True)) if count else {}
                refine=re.search(rb"finish ([\d ]+)",p.stderr)
                refinement=dict(zip(FINISH,map(int,refine[1].split()),strict=True)) if refine else {}
                prefix=re.search(rb"prefix (\d+) (\d+)",p.stderr)
                pre_score=int(prefix[1]) if prefix else 0
                pre_hash=prefix[2].decode() if prefix else ""
                if prefix:
                    assert score>=pre_score
                    if "finish" in arm or "terminal" in arm:
                        assert score-pre_score==refinement["terminal_gain"]
                r={"group":args.group,**row,"edges":edges,"input_sha":hashlib.sha256(text).hexdigest(),"output_sha":hashlib.sha256(p.stdout).hexdigest(),"arm":arm,"score":score,"model":model,"common":warm_score,"common_hash":warm_hash,"time_prefix":pre_score,"time_prefix_hash":pre_hash,"wall_s":f"{sec:.6f}","roots":levels[0],"depth10":levels[-1],"weight_at_10":depth_weight[-1],"depth_bins":"/".join(map(str,levels)),"weight_bins":"/".join(map(str,depth_weight)),**c,**refinement}
                writer.writerow(r);f.flush()
                print(f"{args.group}/{row['file']} {arm:10} {score:>7} {sec:.4f}s warm {warm_score} pairGain {c.get('pair_gain','-')}",flush=True)
if __name__=="__main__":main()
