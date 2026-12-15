#!/usr/bin/env python3
"""Record responses that the official tester sends; forward all protocol bytes unchanged."""
import subprocess,sys
from pathlib import Path

def main():
    judge_in=sys.stdin.buffer; judge_out=sys.stdout.buffer
    p=subprocess.Popen([Path(sys.argv[1]).resolve()],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    try:
        header=judge_in.readline()
        n,*_=map(int,header.split())
        p.stdin.write(header)
        for _ in range(n+1):
            line=judge_in.readline()
            if not line:raise EOFError('missing public-header line')
            p.stdin.write(line)
        p.stdin.flush()
        while True:
            line=p.stdout.readline()
            if not line:raise EOFError('missing solver action')
            judge_out.write(line);judge_out.flush()
            if line.strip()==b'!':break
            tag,total,*points=line.split()
            assert tag==b'?' and len(points)==int(total)
            edges=[]
            for _ in range(int(total)-1):
                edge=judge_in.readline()
                if not edge:raise EOFError('missing judge answer edge')
                edges.extend(edge.split())
                p.stdin.write(edge)
            p.stdin.flush()
            sys.stderr.buffer.write(b'DOT_QUERY '+b' '.join(edges)+b'\n')
        p.stdin.close()
        judge_out.write(p.stdout.read());judge_out.flush()
        assert p.wait(timeout=2)==0
    finally:
        if p.poll() is None:p.kill();p.wait()
if __name__=='__main__':main()
