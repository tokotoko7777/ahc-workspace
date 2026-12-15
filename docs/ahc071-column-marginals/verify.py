#!/usr/bin/env python3
import argparse,csv,hashlib,re,subprocess,tempfile,time
from pathlib import Path

def replay(data,answer):
    w,h,k,*a=map(int,data.split())
    prices=dict(zip((1,3,5,7,9),a[:5]))
    holes=list(zip(a[5::2],a[6::2],strict=True))
    assert len(holes)==k and len(set(holes))==k
    count,*bs=map(int,answer.split())
    assert 0<=count<=w*h and len(bs)==3*count
    board=[[False]*w for _ in range(h)]
    support=[];money=0
    for x,y,l in zip(bs[::3],bs[1::3],bs[2::3],strict=True):
        assert l in prices and 0<=x<=w-l and 0<=y<h
        for c in range(x,x+l):
            assert not board[y][c]
            board[y][c]=True
        if y:support.append((x+(l-1)//2,y-1))
        money+=prices[l]
    assert all(board[y][x] for x,y in holes+support)
    return money,max(0,w*h*prices[1]-money+1),count

def main():
    p=argparse.ArgumentParser(description="Track serial paired AHC071 runs using the official Rust scorer and independent raster validation")
    p.add_argument("tools",type=Path)
    p.add_argument("csv",type=Path)
    p.add_argument("split",choices=("dev","held","full","distributed"))
    p.add_argument("arms",nargs="+")
    p.add_argument("--start",type=int,default=0)
    p.add_argument("--stop",type=int)
    p.add_argument("--inputs",type=Path)
    a=p.parse_args()
    tool=a.tools.resolve()
    binaries={name:Path(v).resolve() for name,v in (item.split("=",1) for item in a.arms)}
    start,count={"dev":(71121500,16),"held":(71121900,24),"full":(71122100,12),"distributed":(0,100)}[a.split]
    seeds=range(start,start+count)
    fields=("seed","arm","score","cost","brick_count","wall","input_sha","output_sha","initial","beams",
            "rebuilds","strips","solved","strict","sloped","window_gain","strip_nodes","destroyed","merges","merged","mix_comp","mix_exact","mix_largest","mix_gain","mix_nodes","chains","chain_done","chain_strict","chain_gain","rank_hit","rank_miss","dual_iters","dual_seed","dual_lb","left_cost","right_cost","stack_calls","stack_kept","stack_gain","elapsed")
    with tempfile.TemporaryDirectory() as td,a.csv.open("w",newline="") as f:
        tmp=Path(td)
        if a.split!="distributed":
            ss=tmp/"seed.txt";ss.write_text("".join(f"{v}\n" for v in seeds))
            subprocess.run([tool/"gen",ss],cwd=tmp,check=True,capture_output=True)
            indir=tmp/"in"
        else:
            assert a.inputs is not None
            indir=a.inputs.resolve()
        writer=csv.DictWriter(f,fieldnames=fields,lineterminator="\n")
        writer.writeheader()
        for i,seed in enumerate(seeds):
            if i<a.start or (a.stop is not None and i>=a.stop):continue
            inp=indir/f"{i:04}.txt"; data=inp.read_bytes()
            for arm,bin in list(binaries.items())[::1 if i%2==0 else -1]:
                start=time.monotonic()
                rr=subprocess.run([bin],input=data,check=True,timeout=3,capture_output=True)
                wall=time.monotonic()-start
                assert wall<2,(seed,arm,wall,rr.stderr)
                cost,score,bricks=replay(data,rr.stdout)
                stats=dict(re.findall(r'([a-z_]+): ([\d.]+)',rr.stderr.decode()))
                check=re.search(rb'(?i)cost\s*[:=]\s*(\d+)',rr.stderr)
                assert check and int(check[1])==cost,(seed,rr.stderr)
                stats.pop("cost",None)
                ans=tmp/"answer.txt";ans.write_bytes(rr.stdout)
                rust=subprocess.run([tool/"vis",inp,ans],cwd=tmp,capture_output=True,check=True,timeout=8)
                sc=re.search(rb"Score\s*=\s*(\d+)",rust.stdout+rust.stderr)
                assert sc and int(sc[1])==score,(seed,arm,score,rust.stdout,rust.stderr)
                writer.writerow(dict(stats,seed=seed,arm=arm,score=score,cost=cost,brick_count=bricks,
                    wall=f"{wall:.6f}",input_sha=hashlib.sha256(data).hexdigest(),output_sha=hashlib.sha256(rr.stdout).hexdigest()))
                f.flush()
            print(a.split,seed,"OK",flush=True)
if __name__=="__main__":main()

