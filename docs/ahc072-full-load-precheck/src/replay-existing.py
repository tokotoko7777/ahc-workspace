#!/usr/bin/env python3
import csv,subprocess,sys,hashlib,re
from pathlib import Path
from replay import board,decode,traced
origin=Path(sys.argv[1]).resolve()
fresh=Path(sys.argv[2]).resolve()
out=fresh/"run"/"fixed"
out.mkdir(exist_ok=False)
H=lambda x:hashlib.sha256(x).hexdigest()
a=[q for q in csv.DictReader((origin/"run"/"manifest.csv").open())]
orig={(q["kind"],q["file"]):q for q in csv.DictReader((origin/"run"/"portfolio-diagnosis.csv").open())}
assert len(a)==11 and len(orig)==11
rows=[]
for r in a:
    kind,idx=r["kind"],r["file"]
    path=origin/"run"/"fresh"/kind/"in"/(idx+".txt")
    tag=kind+"-"+idx
    buf=path.read_bytes()
    assert H(buf)==r["sha"]
    o=subprocess.check_output([fresh/"build"/"verify-fixed",path,out/tag],text=True,timeout=25)
    (out/(tag+".log")).write_text(o)
    a0,*other=o.splitlines()
    s,*seq=a0.split()
    assert s=="INFO"
    info=dict(zip("load offered suffix".split(),map(int,seq),strict=True))
    assert len(other)==3
    for l in other:
        s,*q=l.split()
        assert s=="ARM"
        x=dict(zip("arm prefix attempted legal pruned bfs states edges work_cpu_us screen_cpu_us".split(),map(int,q),strict=True))
        z=x["arm"]
        f=out/(tag+"."+str(z))
        js=subprocess.check_output([fresh/"build"/"vis",path,f,"--no-vis"],text=True)
        val=re.fullmatch(r"Score = (\d+)\s*",js)
        output=f.read_bytes()
        moves=decode(output)
        b=board(buf)
        frames,walk=traced(b,moves)
        assert val and int(val[1])==len(moves)==x["prefix"]+info["suffix"] and not any(frames[-1][0])
        h=H(output)
        if z:
            assert h==orig[kind,idx]["fixed_and_merge_output_sha"]
        else:
            assert h==H((origin/"run"/"fixed"/(tag+".1")).read_bytes())
        rows.append(r|info|x|dict(sha_out=h,moves=len(moves)))
    print(tag,*other,flush=True)
w=csv.DictWriter((out/"fixed.csv").open("w"),fieldnames=list(rows[0]),lineterminator="\n")
w.writeheader();w.writerows(rows)
