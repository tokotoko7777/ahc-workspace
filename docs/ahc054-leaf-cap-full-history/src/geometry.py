"""Only the frozen synthetic geometries (no external input)."""
from dataclasses import dataclass
from hashlib import sha256

@dataclass(frozen=True)
class Shape:
    name:str
    h:int
    w:int
    b:tuple
    old:frozenset
    initial:frozenset
    a:tuple
    z:tuple
    cap:tuple
    q:tuple
    safe:tuple
    safeq:tuple
    w_seen:tuple
    c:tuple  # unused old replay object's bridge field

    @property
    def cells(self):
        return frozenset((r,c) for r in range(self.h) for c in range(self.w))

def make(name,right,deep,cap,safe):
    a,z=(2,3),(2,right)
    br=2+deep
    fr=br+2
    b=((0,1),(1,1),(2,1),(2,2),a,(1,3),(0,3))
    b+=tuple((0,j) for j in range(4,right+1))+((1,right),z)
    b+=((2,right+1),(2,right+2))+tuple((i,right+2) for i in range(3,fr+1))
    b+=tuple((fr,j) for j in range(right+1,right-2,-1))
    r=((i,j) for i in range(3,br+1) for j in (3,right))
    lr=((br,j) for j in (4,5,*range(7,right)))
    cap,safe=(1,cap),(1,safe)
    old=frozenset((*b,*r,*lr,cap,safe))
    w_seen=(br,6)
    return Shape(name,9,15,b,old,old,a,z,cap,(2,cap[1]),safe,(2,safe[1]),w_seen,w_seen)

def shapes():
    return (make("near-10",9,2,5,7),
            make("wide-11",10,2,6,8),
            make("deep-11",10,3,5,8))

def orders(cells):
    assert len(cells)==9*15
    h={(1,9),(1,10)}
    tail_goal=((5,4),(5,5),(6,4),(6,5))
    fallback=((7,11),(7,10),(7,0))
    for i,launch in enumerate(sorted(h)):
        for j,goal in enumerate(tail_goal):
            for u,spare in enumerate((((2,5),(2,6)),((2,6),(2,5)))):
                p=(launch,goal,*spare,*fallback)
                assert len(set(p))==len(p) and (0,1) not in p
                for v in range(3):
                    def key(pos):
                        r,c=pos
                        return sha256(f"leaf-cap-fixed-v1:{i}/{j}/{u}/{v}/{r}/{c}".encode()).digest(),r,c
                    rest=sorted(cells-{(0,1)}-set(p),key=key)
                    yield f"{i}.{j}.{u}.{v}",p+tuple(rest)
