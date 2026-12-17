"""Audit-only virtual solver that faithfully replays an already scored question prefix."""
import sys
p=open(sys.argv[1],'rb');f=sys.stdin.buffer;out=sys.stdout.buffer
n,m,*_=map(int,f.readline().split()); assert len(f.readline().split())==m
for _ in range(n):assert len(f.readline().split())==4
for q in p:
    if q==b'!\n':out.write(q+p.read());out.flush();break
    assert q.startswith(b'? ')
    k=int(q.split()[1]);out.write(q);out.flush()
    for _ in range(k-1):assert len(f.readline().split())==2
