"""Frozen artificial boards and deterministic complete rankings. No file/input reader."""
from dataclasses import dataclass, replace
from hashlib import sha256

DIR = ((-1,0),(1,0),(0,-1),(0,1))

@dataclass(frozen=True)
class Board:
    name: str
    h: int
    w: int
    b: tuple
    old: frozenset
    initial: frozenset
    a: tuple
    z: tuple
    u: tuple
    v: tuple
    c: tuple
    leaf: tuple
    slots: tuple
    prefixes: tuple
    flipped: bool=False

    @property
    def cells(self):
        return frozenset((r,c) for r in range(self.h) for c in range(self.w))

def make(name, depth, bend=False, ar=2):
    br, fr = ar+depth, ar+depth+2
    a, z, u, v = (ar,3),(ar,9),(br,5),(br,7)
    bridge, leaf = (br,6),(br+1,5)
    b = [(r,1) for r in range(ar+1)] + [(ar,2),a]
    if bend:
        b += [(r,3) for r in range(ar-1,-1,-1)]
        b += [(0,c) for c in range(4,10)]
        b += [(r,9) for r in range(1,ar+1)]
    else:
        b += [(ar,c) for c in range(4,10)]
    b += [(ar,10),(ar,11)] + [(r,11) for r in range(ar+1,fr+1)]
    b += [(fr,c) for c in (10,9,8)]
    old = frozenset(b+[(r,c) for r in range(ar+1,br+1) for c in (3,9)]
                    +[(br,c) for c in (4,5,7,8)])
    mid = ((ar+1,5),(ar+1,7)) if bend else ((1,4),(1,8))
    slots = (bridge,leaf,(br+1,7),(ar+1,1),*mid,(fr+1,9),(br,2),(ar-1,11))
    r, l = (ar-1,9),(ar-1,3)
    dl, dr = (br+1,3),(br+1,9)
    ul, ur = (br-1,3),(br-1,9)
    dl2, dr2 = (br+1,4),(br+1,8)
    prefixes = (
      (r,dl,ul,ur,l), (r,dl2,dl,dr,ul), (r,(br,1),dl2,ul,dr),
      (r,(br+1,2),dl,ur,(1,6)), (l,dr,ur,ul,r), (l,dr2,dr,dl,ur),
      (r,bridge,dl2,dr2,ul), (dr,dl,dl2,dr2,r)
    )
    return Board(name,fr+2,13,tuple(b),old,old|frozenset(slots),a,z,u,v,
                 bridge,leaf,slots,prefixes)

def mirror(g):
    def m(p): return p[0],g.w-1-p[1]
    def t(x): return tuple(map(m,x))
    return replace(g,name=g.name+"-mirror",b=t(g.b),old=frozenset(t(g.old)),
                   initial=frozenset(t(g.initial)),a=m(g.a),z=m(g.z),u=m(g.u),
                   v=m(g.v),c=m(g.c),leaf=m(g.leaf),slots=t(g.slots),
                   prefixes=tuple(t(x) for x in g.prefixes),flipped=True)

def fixtures():
    for src in (make("strict2",2),make("strict3",3),make("equal2",2,True)):
        yield src
        yield mirror(src)

def tapes(g):
    def pre_m(p): return (p[0],g.w-1-p[1]) if g.flipped else p
    for i,prefix in enumerate(g.prefixes):
        assert len(set(prefix)) == len(prefix) and g.b[0] not in prefix
        assert set(prefix) <= g.cells
        src = g.name.removesuffix("-mirror")
        for j in range(4):
            def key(p):
                r,c = pre_m(p)
                return sha256(f"retained-loop-v1:{src}:{i}:{j}:{r}:{c}".encode()).digest(),r,c
            tail = sorted(g.cells-{g.b[0]}-set(prefix),key=key)
            yield f"{i}.{j}",tuple(prefix)+tuple(tail)

def rejected_geometry():
    g=make("shorter",2,True,3)
    yield g,g.c,"shorter"
    g=make("triple",2)
    c=(3,4)
    yield replace(g, initial=g.initial|{c}),c,"contact-count"
    g=make("same",2)
    c,extra=(5,3),(5,4)
    yield replace(g, old=g.old|{extra},initial=g.initial|{extra,c}),c,"same-anchor"
