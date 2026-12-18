"""Flat invented grid, independent stock optimism vs a legal joint improvement."""
from pathlib import Path
import re, subprocess, tempfile
from replay import replay

root=Path.cwd()
binary=(root/"run/profile-multicut-tape-splices").resolve()
scorer=(root/"run/native/exact-target/release/vis").resolve()
for k in (1,2):
    with tempfile.TemporaryDirectory(prefix="ahc023-strict-stock-fixture-") as temp:
        q=Path(temp)
        # A shared crop is wanted in both halves; the positive fixture
        # uses distinct D to prevent a backbone from already creating
        # a transit slot eligible for the second crop.
        jobs="1 3\n"+("1 5\n" if k==2 else "")
        data=("8 3 4 1\n"+"0000\n"*2+"000\n"*3+str(k)+"\n"+jobs).encode()
        (q/"in.txt").write_bytes(data)
        a=b"1\n1 0 0 1\n"
        b=f"1\n{k} 0 3 1\n".encode()
        (q/"a.txt").write_bytes(a)
        (q/"b.txt").write_bytes(b)
        base_expected=5 if k==2 else 3
        total_expected=8 if k==2 else 3
        assert replay(data,a)[1]==3 and replay(data,b)[1]==base_expected
        path=subprocess.run([binary,q/"a.txt",q/"b.txt",q],input=data,capture_output=True,check=True)
        p={k.decode():int(v) for k,v in re.findall(rb"([a-z0-9_]+)=(-?\d+)",path.stderr)}
        assert p["cut_count"]==1 and p["strict0"]==2 and p["cap0"]==0
        assert p["strict"]==p["repair"]==total_expected
        assert p["false_stock_win0"]==(k==1)
        expected={"projection":base_expected,"skeleton":base_expected,"strict":total_expected,"repair":total_expected}
        for arm,area in expected.items():
            out=q/(arm+".txt")
            sc,value,*_=replay(data,out.read_bytes())
            assert value==area
            audit=subprocess.run([scorer,q/"in.txt",out],cwd=q,capture_output=True,check=True)
            assert audit.stdout==f"Score = {sc}\n".encode()
        print(f"Synthetic {k=} strict raw area {p['strict']}, unshared false promotions {p['false_stock_win0']}; 4 official/Python exact",flush=True)
