#!/usr/bin/env python3
"""Independently feed only the public header until the entire deck is flushed."""
from hashlib import sha256
from pathlib import Path
import os
import selectors
import subprocess
import time
import sys
from benchmark import replay

def check(prog,case):
    data=case.read_bytes()
    first,rest=data.split(b"\n",1)
    n,m,l,u=map(int,first.split())
    with subprocess.Popen([prog],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,bufsize=0) as p:
        try:
            p.stdin.write(first+b"\n")
            p.stdin.flush()
            read=selectors.DefaultSelector()
            read.register(p.stdout, selectors.EVENT_READ)
            pending=b""
            until=time.monotonic()+1.0
            while b"\n" not in pending:
                left=until-time.monotonic()
                assert left>0 and read.select(left),"deck was not flushed before sending B"
                chunk=os.read(p.stdout.fileno(),32768)
                assert chunk,"solver closed before deck"
                pending+=chunk
            read.close()
            deck,extra=pending.split(b"\n",1)
            assert not extra.strip(),"solver output assignment before reading B"
            vals=tuple(map(int,deck.split()))
            assert len(vals)==n and all(1<=v<=u for v in vals)
            answer,diag=p.communicate(input=rest,timeout=2.02)
            assert p.returncode==0,diag
        finally:
            if p.poll() is None:p.kill()
    s,e,_,a,*_=replay(data,deck+b"\n"+answer)
    assert tuple(vals)==a
    return len(vals),sha256(" ".join(map(str,vals)).encode()).hexdigest(),s,e

if __name__=="__main__":
    exe=Path(sys.argv[1]).resolve()
    deckhash=None
    for a in sys.argv[2:]:
        p=Path(a)
        n,sha,score,e=check(exe,p)
        if deckhash is None:deckhash=sha
        assert deckhash==sha
        print(f"{p.name}: flushed {n} cards before any B; hash={sha}; score={score}; E={e}")
