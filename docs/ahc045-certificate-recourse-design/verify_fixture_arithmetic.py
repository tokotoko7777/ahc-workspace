#!/usr/bin/env python3
"""Artificial integer geometry only. No contestant I/O, official tools, or natural instances."""
from collections import defaultdict
from fractions import Fraction
from itertools import combinations
from math import isqrt
from pathlib import Path
import json


def exhaustive_tree(points, labels):
    def edge(i,j):
        x,y=points[i]
        a,b=points[j]
        return isqrt((x-a)**2+(y-b)**2),i,j
    all_edges=tuple(sorted(edge(i,j) for i,j in combinations(labels,2)))
    def connected(edges):
        seen={labels[0]}
        while True:
            more=seen|{j if i in seen else i for _,i,j in edges if i in seen or j in seen}
            if more==seen:return len(seen)==len(labels)
            seen=more
    # The lexicographically earliest independent basis in the total edge order
    # is the canonical Kruskal tree. Sum is independently recorded as a check.
    result=next(t for t in combinations(all_edges,len(labels)-1) if connected(t))
    return sorted((i,j) for _,i,j in result),sum(w for w,_,_ in result)


def value(points,partition):
    return sum(exhaustive_tree(points,g)[1] for g in partition)


def expected(worlds, response):
    buckets=defaultdict(list)
    for z in worlds:buckets[response(z)].append((z["A"],z["B"]))
    return Fraction(sum(min(sum(x) for x in zip(*xs)) for xs in buckets.values()),len(worlds))


def as_key(t):
    return tuple(map(tuple,t))


def main():
    t=json.loads(Path("FIXTURE_READBACK.json").read_text())
    worlds=t["geo"]
    labels=tuple(range(6))
    A=((0,1,3),(2,4,5))
    B=((0,2,3),(1,4,5))
    results=[]
    for z in worlds:
        pts=z["points"]
        union,_=exhaustive_tree(pts,labels)
        target,_=exhaustive_tree(pts,(0,1,3))
        assert tuple(union)==as_key(z["union"])
        assert tuple(target)==as_key(z["target"])
        assert (value(pts,A),value(pts,B))==(z["A"],z["B"])
        balanced=[]
        for left in combinations(labels,3):
            if 0 not in left:continue
            right=tuple(i for i in labels if i not in left)
            cross=sum((i in left)!=(j in left) for i,j in union)
            balanced.append((value(pts,(left,right)),cross==1))
        assert len(balanced)==10
        results.append((min(p[0] for p in balanced),min(v for v,cert in balanced if cert)))
    assert results==[(41,46),(36,36)]
    assert expected(worlds,lambda z:())==Fraction(81,2)
    assert expected(worlds,lambda z:as_key(z["union"]))==Fraction(81,2)
    assert expected(worlds,lambda z:as_key(z["target"]))==Fraction(77,2)
    for z in t["parity"]:
        a,b=z["bits"]
        pts=((12*a,4),(12*b,4),(6,8),(6,0),(0,5),(0,2))
        assert z["A"]==value(pts,((0,1),(2,3)))
        assert z["B"]==value(pts,((0,2),(1,3)))
        for key,ask in [("left",(0,4,5)),("right",(1,4,5)),("mixed",(0,1,2))]:
            assert tuple(exhaustive_tree(pts,ask)[0])==as_key(z[key])
    parity=t["parity"]
    values=[expected(parity,key) for key in (
        lambda z:(),lambda z:as_key(z["left"]),lambda z:as_key(z["right"]),
        lambda z:(as_key(z["left"]),as_key(z["right"])),lambda z:as_key(z["mixed"]))]
    assert values==[14,14,14,11,11]
    print("artificial balanced optima 41/36; one-tree-cut 46/36; exact policy arithmetic checked")


if __name__=="__main__":
    main()
