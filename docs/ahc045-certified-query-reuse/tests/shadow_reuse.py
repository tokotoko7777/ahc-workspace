#!/usr/bin/env python3
"""No new questions: examine only connected subtrees of earlier replies."""
import argparse,csv,json,re,subprocess
from collections import Counter
from pathlib import Path
from independent import score
from verify_path_certificate import mst
p=argparse.ArgumentParser()
p.add_argument('root',type=Path)
p.add_argument('splits',nargs='+')
a=p.parse_args()
def examine(data,raw,L):
    N,M,_,_,_=map(int,data.splitlines()[0].split())
    sizes=list(map(int,data.splitlines()[1].split()))
    # Coordinates are parsed only after solver exit, to regenerate prior true
    # oracle replies and calculate postdecision savings of the certified move.
    xy=[tuple(map(int,l.split())) for l in data.splitlines()[N+2:]]
    assert len(xy)==N
    physical=data.splitlines()[2:N+2]
    boxes=[tuple(map(int,l.split())) for l in physical]
    def cost(a,b):
        x,y=boxes[a],boxes[b]
        return ((x[0]+x[1]-y[0]-y[1])**2+(x[2]+x[3]-y[2]-y[3])**2)
    tape=raw.splitlines();end=tape.index(b'!');t=len(sizes)
    owner={};group=[]
    s=end+1
    for i,n in enumerate(sizes):
        g=set(map(int,tape[s].split()));group.append(g)
        assert len(g)==n;owner.update({v:i for v in g})
        s+=n
    assert len(owner)==N and s==len(tape)
    seen=set();options=[]
    stats=Counter()
    for line in tape[:end]:
        C=set(map(int,line.split()[2:]));assert len(C)<=L
        H=sorted({owner[q] for q in C if sizes[owner[q]]>=2 and group[owner[q]]<=C})
        if len(H)<2:continue
        stats["two_group_questions"]+=1
        T=mst(C,xy)
        for i,a in enumerate(H):
            for b in H[i+1:]:
                A,B=group[a],group[b];U=A|B
                if (a,b) in seen:continue
                K=[(x,y,d) for x,y,d in T if x in U and y in U]
                stats["eligible_pairs"]+=1
                if len(K)!=len(U)-1:continue
                seen.add((a,b));stats["induced_exact"]+=1
                stats["superset_induced"]+=len(C)>len(U)
                assert K==mst(U,xy)
                orig=sum(d for x,y,d in mst(A,xy)+mst(B,xy))
                opt=[]
                for x,y,d in K:
                    if (x in A)==(y in A):continue
                    X={x}
                    for _ in U:
                        for s,t,l in K:
                            if (s,t)==(x,y):continue
                            if s in X or t in X:X|={s,t}
                    Y=U-X
                    if sorted([len(X),len(Y)])!=sorted([len(A),len(B)]):continue
                    if {frozenset(X),frozenset(Y)}=={frozenset(A),frozenset(B)}:continue
                    assert [z for z in K if z[0] in X and z[1] in X]==mst(X,xy)
                    assert [z for z in K if z[0] in Y and z[1] in Y]==mst(Y,xy)
                    saving=orig-(sum(z[2] for z in K)-d);assert saving>=0
                    opt.append((cost(x,y),x,y,saving,max(len(X-A),len(Y-B))))
                if opt:
                    rank,x,y,saving,moved=max(opt)
                    stats["pairs_with_cut"]+=1
                    stats["pairs_strict_after"]+=saving>0
                    options.append((rank,a,b,saving,moved))
    used=set()
    for _,a,b,s,m in sorted(options,reverse=True):
        if {a,b}&used:continue
        used|={a,b};stats["disjoint_selected"]+=1
        stats["disjoint_saving"]+=s
        stats["disjoint_moves"]+=m
    return stats
out=[]
for split in a.splits:
    d=a.root/'dev'/split
    for row in csv.DictReader((d/'meta.csv').open()):
        data=(d/'in'/(row['file']+'.txt')).read_bytes()
        r=subprocess.run([a.root/'official/tester',a.root/'bin/incumbent'],input=data,capture_output=True,check=True,timeout=2.35)
        z=score(data,r.stdout)
        assert re.findall(rb"^Score = (\d+)$",r.stderr,re.M)==[str(z['score']).encode()]
        stats=examine(data,r.stdout,int(row['L']))
        out.append(dict(split=split,seed=row['seed'],base=z['score'],**stats))
print(json.dumps(out,indent=2))
