#!/usr/bin/env python3
"""Independent live judge for all T queries; compare with the official transcript."""
import hashlib,pathlib,subprocess,sys
exe=pathlib.Path(sys.argv[1]).resolve()
root=pathlib.Path(sys.argv[2])
cpu=sys.argv[3] if len(sys.argv)>3 else "none"
pin=[] if cpu=="none" else ["taskset","-c",cpu]
for data in sorted((root/"in").glob("*.txt")):
    source=list(map(int,data.read_bytes().split()))
    n,T,sd=source[:3]
    assert len(source)==3+4*n+2*T
    obs=source[3:3+2*n]
    truth=list(zip(source[3+2*n:3+4*n:2],source[4+2*n:3+4*n:2],strict=True))
    noise=source[3+4*n:]
    starts=(f"{n} {T} {sd}\n"+"".join(f"{obs[j]} {obs[j+1]}\n" for j in range(0,2*n,2))).encode()
    process=subprocess.Popen(pin+[str(exe)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,bufsize=-1)
    best=sum(map(sum,truth))
    history=[]
    try:
        def read():
            while True:
                line=process.stdout.readline()
                assert line,"EOF"
                history.append(line)
                q=line.strip()
                if q and not q.startswith(b"#"):
                    return q
        process.stdin.write(starts)
        process.stdin.flush()
        for t in range(T):
            k=int(read())
            assert 0<=k<=n
            placed={};last=-1;loss=best0=sum(map(sum,truth))
            for _ in range(k):
                p,r,d,b=read().split()
                i,rot,anchor=int(p),int(r),int(b)
                assert last<i<n and rot in (0,1) and d in (b"L",b"U") and (anchor==-1 or anchor in placed)
                last=i;u,v=truth[i]
                if rot:u,v=v,u
                # Placed box bounds are [(min x,max x),(min y,max y)].
                axis=int(d==b"L")
                w,h=(u,v) if axis==0 else (v,u)
                x=0 if anchor<0 else placed[anchor][axis][1]
                z=max([0]+[rect[axis^1][1] for rect in placed.values() if x<rect[axis][1] and x+w>rect[axis][0]])
                rect=((x,x+w),(z,z+h)) if axis==0 else ((z,z+h),(x,x+w))
                assert not any(all(a[0]<b[1] and a[1]>b[0] for a,b in zip(rect,q)) for q in placed.values())
                placed[i]=rect
                loss-=u+v
            spans=[max([0]+[r[j][1] for r in placed.values()]) for j in (0,1)]
            best=min(best,loss+sum(spans))
            result=[min(10**9,max(1,spans[j]+noise[t*2+j])) for j in (0,1)]
            process.stdin.write(f"{result[0]} {result[1]}\n".encode())
            process.stdin.flush()
        process.stdin.close()
        rest=process.stdout.read()
        assert not [b for b in rest.splitlines() if b.strip() and not b.lstrip().startswith(b"#")]
        assert process.wait(timeout=2)==0,process.stderr.read()
        digest=hashlib.sha256(b"".join(history)+rest).hexdigest()
        official=(root/f"{data.stem}-{exe.name}.out").read_bytes()
        assert b"".join(history)+rest==official
        s=(root/f"{data.stem}-{exe.name}.stderr").read_text()
        assert s.strip()==f"Score = {best}"
        print(f"{data.stem},{exe.name},{best},{T},{digest}",flush=True)
    finally:
        if process.poll() is None:
            process.kill();process.wait()
