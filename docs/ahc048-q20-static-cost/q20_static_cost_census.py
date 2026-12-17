#!/usr/bin/env python3
"""Static operation census over already preserved synthetic boards; no scorer."""
import argparse
import hashlib
import json
from pathlib import Path
import tarfile

READBACK="a51eaa54313b4d2afdc6aa85db667dbf0e77ad7ddc8f17a84dfed5175959c506"
SAFETY="fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f"
MONO="5946b473a710161eaf5ef405d20efcebfbaacaf2c7d92a102c8dfa2747b9dac9"
NAMES=("dry","ghost_transfer","ghost_capped","mixed6_padded","half_padded","nonintegral_domain")


def sha(b):return hashlib.sha256(b).hexdigest()
def cell(r,c):return r*20+c
def edge(u,v):return tuple(sorted((u,v)))


def expected():
    P=set()
    for r in range(19):
        for c in (6,13):P.add(edge(cell(r,c),cell(r+1,c)))
    P.update(edge(c,c+1) for c in range(6,13))
    assert len(P)==45
    allowed=set()
    open_=set(P)
    heads=set()
    for i in range(27):
        r=1+2*(i//3)
        z=i%3
        c=(5,7,14)[z]
        bus=13 if z==2 else 6
        sign=-1 if z==0 else 1
        cells=[cell(r,c+sign*j) for j in range(6)]+[cell(r+1,c+sign*j) for j in reversed(range(6))]
        heads.add(cells[0])
        for j in range(11):
            q=edge(cells[j],cells[j+1])
            allowed.add(q)
            if j!=9:open_.add(q)
        left=edge(cell(r,bus),cells[0])
        right=edge(cell(r+1,bus),cells[-1])
        allowed|={left,right}
        open_.add(right)
    assert len(allowed)==351 and not allowed&P and len(open_)==342
    return open_,allowed,heads


def counts(name,b):
    init,allowed,heads=expected()
    lines=b.decode("ascii").splitlines()
    opened=set()
    for r,row in enumerate(lines[:39]):
        for c,a in enumerate(map(int,row.split())):
            u=cell(r if r<20 else r-20,c)
            v=u+(1 if r<20 else 20)
            if a==0:opened.add(edge(u,v))
    W=V=H=out=off_add=off_serve=0
    for row in lines[39:]:
        op,r,c,*x=map(int,row.split())
        u=cell(r,c)
        if op==1:
            V+=1
            off_add+=(u!=6 and u not in heads)
        if op==2:
            H+=1
            off_serve+=(u!=6)
        if op==4:
            W+=1
            out+=edge(u,cell(*x)) not in allowed
    assert W+V+H==len(lines)-39
    # No timing. The existing BFS calls its in-bounds neighbour lambda exactly
    # 1520 times per traversal, but some skip a wall check on already seen ids.
    return dict(name=name,raw_sha=sha(b),H=H,V=V,W=W,O=len(lines)-39,
                bfs_vertex_visits=400*(1+W),bfs_neighbour_calls=1520*(1+W),
                q20_initial_exact=opened==init,off_wall=out,off_add=off_add,off_serve=off_serve)


def main():
    p=argparse.ArgumentParser()
    for flag in ("cpp-replay","cpp-readback","previous-safety","previous-q20-mono"):
        p.add_argument("--"+flag,required=True,type=Path)
    a=p.parse_args()
    assert sha(a.cpp_readback.read_bytes())==READBACK
    src=a.previous_safety.read_bytes()
    mono=a.previous_q20_mono.read_bytes()
    assert sha(src)==SAFETY and sha(mono)==MONO
    rows=[]
    records={t["id"]:t for t in json.loads(a.cpp_readback.read_bytes())["cases"]}
    with tarfile.open(a.cpp_replay,"r:gz") as t:
        for n in NAMES:
            raw=t.extractfile("cpp-evidence/"+n+"/board.txt").read()
            assert sha(raw)==records[n]["fixture"][1]
            rows.append(counts(n,raw))
    six=src.split(b"BOARD ok complete ",1)[1].split(b"\n",1)[1].removesuffix(b"END ok\n")
    rows.extend((counts("prior_raw_mixed6",six),counts("prior_raw_complete_mono15",mono)))
    print(json.dumps(dict(figure=rows,permanent=45,mutable=351,initial_open=342,
                          prior_readback=READBACK,mode="cold static arithmetic only"),
                     indent=2,sort_keys=True))


if __name__=="__main__":
    main()
