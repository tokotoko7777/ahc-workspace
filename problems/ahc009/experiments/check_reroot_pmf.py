import csv,hashlib,math,random,subprocess
from pathlib import Path
with Path("grid-score-pointer-official-actions.tsv").open() as h:
    archive=list(csv.DictReader(h,delimiter="\t"))[::4]
dc={"U":(-1,0),"D":(1,0),"L":(0,-1),"R":(0,1)}
rng=random.Random(610)
checked=0
for record in archive:
    inp=(Path("tools/in")/(record["case"]+".txt")).read_bytes()
    assert hashlib.sha256(inp).hexdigest()==record["input_sha256"]
    first,*w=inp.decode().splitlines()
    sy,sx,gy,gx=map(int,first.split()[:4]);p=float(first.split()[4])
    paths=[record["actions"]]
    for _ in range(6):
        x=list(paths[0])
        for _ in range(12): x[rng.randrange(130)]=rng.choice(tuple(dc))
        paths.append("".join(x))
    got=subprocess.check_output(["bin/reroot-pmf-check"],input=inp+("\n".join(paths)+"\n").encode()).decode().splitlines()
    assert len(got)==len(paths)*4
    for z,path in enumerate(paths):
        live={(sy,sx):1.};gone=0.
        for t,c in enumerate(path[:120],1):
            dy,dx=dc[c]
            next_={}
            for (y,x),v in sorted(live.items()):
                Y,X=y+dy,x+dx
                if 0<=Y<20 and 0<=X<20 and (w[y][min(x,X)] if dx else w[20+min(y,Y)][x])=='0':
                    next_[y,x]=next_.get((y,x),0.)+v*p
                    next_[Y,X]=next_.get((Y,X),0.)+v*(1.-p)
                else:next_[y,x]=next_.get((y,x),0.)+v
            gone+=next_.pop((gy,gx),0.)
            live=next_
            if t%30==0:
                v=[0.]*26
                for (y,x),p_ in live.items():v[y//4*5+x//4]+=p_
                v[25]=gone
                observed=list(map(float,got[z*4+t//30-1].split()))
                assert len(observed)==26
                assert math.isclose(sum(observed),1.,rel_tol=0,abs_tol=2e-12)
                assert max(abs(a-b) for a,b in zip(v,observed))<2e-12
                checked+=len(v)
print("matched bins:",checked,"boards:",len(archive),"paths per board:",len(paths))
