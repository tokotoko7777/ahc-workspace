#!/usr/bin/env python3
from pathlib import Path
import subprocess,sys,hashlib,re,csv
from replay import board,decode,traced

p=Path(sys.argv[1]).resolve()
out=p/"run"/"fixed"
out.mkdir(exist_ok=False)
stats=[]
H=lambda b:hashlib.sha256(b).hexdigest()
for r in csv.DictReader((p/"run"/"manifest.csv").open()):
    tag=r["kind"]+"-"+r["file"]
    case=p/"run"/"fresh"/r["kind"]/"in"/(r["file"]+".txt")
    before=case.read_bytes()
    assert H(before)==r["sha"]
    b=board(before)
    q=subprocess.run([p/"build"/"initial",case,out/tag],capture_output=True,check=True,timeout=30)
    (out/(tag+".log")).write_bytes(q.stdout)
    info,inst,ledger={},{},[]
    for l in q.stdout.splitlines():
        key,*values=l.split()
        if key==b"INFO":
            info=dict(zip("color home fixed_merge geometry_rank size_a size_b meeting_count suffix backup cpu_us".split(),
                          map(int,values),strict=True))
        elif key==b"BRANCH":
            j,*z=map(int,values);inst[j]=z
        else:
            assert key==b"ARM"
            ledger.append(dict(zip("arm prefix moves offers legal selected merge first_arrival joint_arrival joints bfs states edges arm_cpu_us".split(),
                                   map(int,values),strict=True)))
    assert len(ledger)==4
    a,b0=inst[0],inst[1]
    targets=set(a)|set(b0)
    assert len(a)==info["size_a"] and len(b0)==info["size_b"] and len(targets)==len(a)+len(b0)
    base,prefix_state=b.initial,list(b.initial);home=(0,)*b.colors
    if targets:
        c=info["color"]
        assert b.nests[info["home"]]==c
        for v in targets:
            assert prefix_state[v]==(c,)
            prefix_state[v]=()
        home=tuple(len(targets)if i==c else 0 for i in range(b.colors))
    suffix=None
    for z in ledger:
        result=out/(tag+"."+str(z["arm"]))
        raw=result.read_bytes()
        sol=decode(raw)
        assert len(sol)==z["moves"]==z["prefix"]+info["suffix"]
        assert sol[z["prefix"]:]==(suffix if suffix is not None else sol[z["prefix"]:])
        suffix=sol[z["prefix"]:]
        frames,_=traced(b,sol)
        assert frames[z["prefix"]]==(tuple(prefix_state),home)
        assert not any(frames[-1][0])
        assert sum(frames[-1][1])==sum(map(len,base))
        vis=subprocess.run([p/"build"/"vis",case,result,"--no-vis"],check=True,capture_output=True,timeout=6)
        s=re.fullmatch(rb"Score = (\d+)\s*",vis.stdout)
        assert s and int(s[1])==len(sol)
        if z["selected"]>=0 and z["arm"] in (1,2,3):
            c=info["color"]
            e=list(base)
            t=z["merge"]
            for v in a:e[v]=()
            if t>=0:e[t]=e[t]+(c,)*len(a)
            rec=tuple(len(a)if i==c and t<0 else 0 for i in range(b.colors))
            assert frames[z["first_arrival"]]==(tuple(e),rec)
            if z["arm"]>=2:
                assert 0<=t<len(base) and b.nests[t]<0 and t not in targets
                for v in b0:e[v]=()
                e[t]=e[t]+(c,)*len(b0)
                assert frames[z["joint_arrival"]]==(tuple(e),(0,)*b.colors)
                assert z["joints"]==1
        stats.append(r|info|z|dict(branch_a=":".join(map(str,a)),branch_b=":".join(map(str,b0)),sha_out=H(raw)))
    print(tag,len(targets),[z["prefix"] for z in ledger],[z["moves"]for z in ledger],flush=True)
with (out/"scores.csv").open("w") as f:
    w=csv.DictWriter(f,list(stats[0]),lineterminator="\n");w.writeheader();w.writerows(stats)
