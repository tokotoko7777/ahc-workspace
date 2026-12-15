#!/usr/bin/env python3
"""Official tools plus independent component/finance simulator."""
import argparse,csv,hashlib,io,pathlib,re,subprocess,time

SETS={"dev":(430202615,8),"holdout":(430204715,24),"bare":(430206815,4),"stress":(430208915,4),"sparse":(430210915,4)}
DIRS=((0,-1),(0,1),(-1,0),(1,0))
MASK= (15,3,12,9,5,6,10)
JOINT="rounds bfs pair_evals nonpositive_options chosen joins poor negative zero paired_income shared winning_joins winning_poor winning_zero winning_shared".split()
def replay(data,out):
    inp=list(map(int,data.split()))
    n,m,cash,T=inp[:4]
    assert len(inp)==4+4*m
    homes=[0]*(n*n);work=[0]*(n*n);fare=[]
    for i,(a,b,c,d) in enumerate(zip(inp[4::4],inp[5::4],inp[6::4],inp[7::4],strict=True)):
        v=abs(a-c)+abs(b-d)
        assert v>4
        fare.append(v)
        for dr in range(-2,3):
            for dc in range(-2,3):
                if abs(dr)+abs(dc)>2:continue
                if 0<=a+dr<n and 0<=b+dc<n:homes[(a+dr)*n+b+dc]|=1<<i
                if 0<=c+dr<n and 0<=d+dc<n:work[(c+dr)*n+d+dc]|=1<<i
    parent=list(range(n*n));size=[1]*(n*n)
    H=[0]*(n*n);W=[0]*(n*n)
    tile=[-1]*(n*n)
    seen=0;rate=0
    def root(a):
        while parent[a]!=a:
            parent[a]=parent[parent[a]]
            a=parent[a]
        return a
    def connect(a,b):
        a,b=root(a),root(b)
        if a==b:return a
        if size[a]<size[b]:a,b=b,a
        parent[b]=a;size[a]+=size[b]
        H[a]|=H[b];W[a]|=W[b]
        return a
    o=[q.split() for q in out.decode().splitlines() if q.strip() and not q.lstrip().startswith('#')]
    assert len(o)==T
    first_service=0;st=rail=waits=0
    paid_build=0;collected=0;max_rate=0
    income100=income200=0
    for day,tok in enumerate(o,1):
        if tok==['-1']:waits+=1
        else:
            tp,a,b=map(int,tok)
            assert 0<=tp<=6 and 0<=a<n and 0<=b<n
            p=a*n+b
            assert tile[p]!=0 and (not tp or tile[p]==-1)
            cost=100 if tp else 5000
            assert cash>=cost,(day,cash,tok)
            cash-=cost;paid_build+=cost
            tile[p]=tp
            if tp==0:
                st+=1
                q=root(p);H[q]|=homes[p];W[q]|=work[p]
            else:rail+=1
            for k,(dr,dc) in enumerate(DIRS):
                r,c=a+dr,b+dc
                if not(0<=r<n and 0<=c<n):continue
                y=r*n+c
                if tile[y]>=0 and MASK[tp]>>k&1 and MASK[tile[y]]>>(k^1)&1:
                    connect(p,y)
            q=root(p)
            new=(H[q]&W[q])&~seen
            seen|=new
            while new:
                z=new&-new
                rate+=fare[z.bit_length()-1]
                new^=z
        if rate and not first_service:first_service=day
        if day==100:income100=rate
        if day==200:income200=rate
        cash+=rate;collected+=rate;max_rate=max(max_rate,rate)
    return dict(score=cash,stations=st,rails=rail,waits=waits,first_income=first_service,
                rate100=income100,rate200=income200,final_income=rate,
                m=m,initial=inp[2],paid_build=paid_build,collected=collected)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("tools",type=pathlib.Path);p.add_argument("run",type=pathlib.Path);p.add_argument("group",choices=SETS)
    p.add_argument("--arms",required=True);p.add_argument("--cpu",default="7");p.add_argument("--label")
    p.add_argument("--previous",type=pathlib.Path,action="append",default=[]);p.add_argument("--published",type=pathlib.Path,required=True)
    p.add_argument("--system",type=pathlib.Path,required=True);p.add_argument("--start",type=int,default=0)
    args=p.parse_args()
    tool=args.tools.resolve();root=args.run.resolve();group=root/(args.label or args.group)
    group.mkdir(parents=True,exist_ok=True)
    a,size=SETS[args.group];seeds=list(range(a,a+size))
    forbidden=set(map(int,args.system.read_text().split()))|set(map(int,args.published.read_text().split()))
    for old in args.previous:forbidden.update(map(int,old.read_text().split()))
    assert set(seeds).isdisjoint(forbidden)
    (group/"seeds.txt").write_text("".join(f"{s}\n" for s in seeds))
    values=subprocess.check_output([str(tool/"gen"),str(group/"seeds.txt"),"--dir",str(group/"in"),"--verbose"]+(["--M","1600"] if args.group=="stress" else ["--M","100"] if args.group=="sparse" else []),text=True)
    chosen=args.arms.split(",");pin=[] if args.cpu=="none" else ["taskset","-c",args.cpu]
    fields="set file seed input_sha output_sha arm system_score model_score wall opens open_hash winner explored_openings".split()+JOINT+"score stations rails waits first_income rate100 rate200 final_income m initial paid_build collected".split()
    with (group/"results.csv").open("w",newline="") as fh:
        w=csv.DictWriter(fh,fieldnames=fields);w.writeheader()
        for idx,r in enumerate(csv.DictReader(io.StringIO(values))):
            if idx<args.start:continue
            r={s:r[s] for s in ("file","seed")}
            fi=group/"in"/(r["file"]+".txt");inp=fi.read_bytes();opens=set()
            for arm in chosen[idx%len(chosen):]+chosen[:idx%len(chosen)]:
                before=time.perf_counter()
                q=subprocess.run(pin+[str(root/arm)],input=inp,capture_output=True,check=True,timeout=3.5)
                elapsed=time.perf_counter()-before
                assert elapsed<3,(r,arm,elapsed)
                fo=group/f'{r["file"]}-{arm}.out';fo.write_bytes(q.stdout)
                (group/f'{r["file"]}-{arm}.stderr').write_bytes(q.stderr)
                result=replay(inp,q.stdout)
                art=subprocess.check_output(pin+[str(tool/"vis"),str(fi),str(fo)],cwd=group,text=True)
                score=re.fullmatch(r"Score = (\d+)\s*",art)
                assert score and int(score[1])==result["score"],(r,arm,art,result)
                declared=re.search(rb"Model = (\d+)",q.stderr)
                if declared:assert int(declared[1])==result["score"]
                meta={}
                x=re.search(rb"(?m)^opens (\d+) (\d+) (-?\d+) (\d+)$",q.stderr)
                if x:
                    val=tuple(map(int,x.groups()));opens.add(val[:2]);assert len(opens)==1,(r,arm,opens)
                    meta.update(dict(zip(("opens","open_hash","winner","explored_openings"),val)))
                y=re.search(rb"(?m)^joint ([\d ]+)$",q.stderr)
                if y:meta.update(dict(zip(JOINT,map(int,y[1].split()),strict=True)))
                id=dict(set=args.group,**r,input_sha=hashlib.sha256(inp).hexdigest(),output_sha=hashlib.sha256(q.stdout).hexdigest(),arm=arm,system_score=int(score[1]),model_score=int(declared[1]) if declared else None,wall=f"{elapsed:.6f}",**meta,**result)
                w.writerow(id);fh.flush()
                print(f"{args.group}/{r['file']} M{result['m']:4} {arm:14} {result['score']:>9} {elapsed:.3f}s "
                    f"poor {meta.get('poor',0)}/{meta.get('winning_poor',0)}, pairs {meta.get('pair_evals',0)}",flush=True)
if __name__=="__main__":main()
