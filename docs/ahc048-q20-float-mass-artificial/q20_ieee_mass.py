#!/usr/bin/env python3
"""AHC048 official-source model: bounded f64 mass and independent scalar probe.
All rounding arithmetic in the certifier is proved with integers/Fraction.
This is not an official scorer, a timing harness, or a candidate generator.
"""
from dataclasses import dataclass
from functools import lru_cache
from fractions import Fraction as F
from math import isqrt, sqrt
from q20_integer_failure_replay import IntegerBoard, exact_replay, point, require

ZERO = F(0)
ONE = F(1)
UNIT_ROUNDOFF = F(1, 1 << 53)
ABS_SUBNORMAL = F(1, 1 << 1074)
MASS_RATIO_FLOOR = F(1, 40)
EXACT_SCALE = 100000


@lru_cache(None)
def p2(e):
    return F(1 << e) if e>=0 else F(1, 1 << -e)


def leading(x):
    assert x>0
    n,d=x.numerator,x.denominator
    e=n.bit_length()-d.bit_length()
    if (n < d<<e if e>=0 else n<<-e < d):
        e-=1
    return e


def grid_round(x, direction=0):
    """Nearest-even (0), directed floor (-1), directed ceil (+1), finite scope."""
    x=F(x)
    if x<0:
        return -grid_round(-x,-direction)
    if not x:
        return ZERO
    e=leading(x)
    require(e<1023,"proof binary64 overflow domain")
    step=p2(max(e-52,-1074))
    s=x/step
    k,r=divmod(s.numerator,s.denominator)
    if (direction>0 and r) or (direction==0 and
          (2*r>s.denominator or (2*r==s.denominator and k&1))):
        k+=1
    return k*step


def rn(x):return grid_round(x)
def down(x):return grid_round(x,-1)
def up(x):return grid_round(x,1)


def rnsqrt(x):
    """Round sqrt of an exact nonnegative rational to binary64, no libm."""
    x=F(x)
    require(x>=0,"sqrt domain")
    if not x:return ZERO
    step=p2(max(leading(x)//2-52,-1074))
    s=x/(step*step)
    a,b=s.numerator,s.denominator
    k=isqrt(a//b)
    test=4*a-(2*k+1)**2*b
    return (k+int(test>0 or (test==0 and k&1)))*step


@dataclass(frozen=True)
class Ball:
    lo: F
    hi: F

    def __post_init__(self):
        require(self.lo<=self.hi,"crossed enclosure")

    def has(self,w):
        return self.lo<=w<=self.hi


def single(x):
    z=F(x)
    return Ball(z,z)


Z=single(ZERO)
U=single(ONE)
SERVE_MIN=rn(ONE-rn(F(1,10**6)))
GEN_FACTOR=rn(F(1,EXACT_SCALE))


def add_lohi(a,b):
    return Ball(rn(a.lo+b.lo),rn(a.hi+b.hi))


def sub_lohi(a,b):
    return Ball(rn(a.lo-b.hi),rn(a.hi-b.lo))


def square_lohi(a):
    l=ZERO if a.has(ZERO) else min(a.lo*a.lo,a.hi*a.hi)
    return Ball(rn(l),rn(max(a.lo*a.lo,a.hi*a.hi)))


def sqrt_lohi(a):
    return Ball(rnsqrt(a.lo),rnsqrt(a.hi))


def clipped(a,lo,hi):
    return Ball(max(a.lo,lo),min(a.hi,hi))


def integer_round_away(x):
    # All score inputs are finite nonnegative. f64::round is ties away.
    require(x>=0,"final rounding sign")
    return (x+F(1,2)).numerator//(x+F(1,2)).denominator


def from_int(cm,source):
    exact=rn(F(cm,EXACT_SCALE))
    generated=rn(cm*GEN_FACTOR)
    require(0<=exact<=1 and 0<=generated<=1,"pigment post parse range")
    if source=="parsed":return single(exact)
    if source=="generator":return single(generated)
    require(source=="both","origin rule")
    return Ball(min(exact,generated),max(exact,generated))


def as_flux(g, x):
    # g is a proved nonnegative exact official floating volume or ingress.
    return Ball(g*x.lo,g*x.hi)


def storage_flux(v,m,w):
    """Preserve concentration; do not divide by any near-zero volume."""
    require(v>=0 and w>=0,"volume positivity")
    if not w:return Z
    require(v>0,"positive child of a zero volume")
    if v<MASS_RATIO_FLOOR:
        return Ball(ZERO,w)
    # Here denominator is exactly known and at least 1/40, no uncertainty or
    # floating division. Products below are exact rational then outward.
    scale=w/v
    return clipped(Ball(down(scale*m.lo),up(scale*m.hi)),ZERO,w)


def join(s,a,b):
    """Both ingredients are exact-real v*c mass boxes, not concentrations."""
    require(s>=0,"negative official total volume")
    if not s:return Z  # Exact official conditional branch, not a tolerance.
    n=add_lohi(Ball(rn(a.lo),rn(a.hi)),Ball(rn(b.lo),rn(b.hi)))
    n=clipped(n,ZERO,s)  # Proven RN monotonicity and c in [0,1].
    if s==1 or n.hi==0 or n.lo==s:
        return n  # Exact special cases of RN(n/s)*s.
    eps=UNIT_ROUNDOFF*n.hi+ABS_SUBNORMAL*s
    return clipped(Ball(down(n.lo-eps),up(n.hi+eps)),ZERO,s)


@dataclass(frozen=True)
class BoundWell:
    vol: F
    m: tuple

    @staticmethod
    def zero():
        return BoundWell(ZERO,(Z,Z,Z))

    def copy_colour(self, volume):
        return BoundWell(volume,tuple(storage_flux(self.vol,z,volume) for z in self.m))

    def at_serve(self):
        require(self.vol>=SERVE_MIN,"machine serve legality")
        # At threshold volume is > 0.99. Concentration is an actual f64.
        return tuple(clipped(Ball(up(z.lo/self.vol),down(z.hi/self.vol)),ZERO,ONE)
                     for z in self.m)


def topology(raw,K,T,H):
    """Rebuild topological events from output walls without using the renderer."""
    board=IntegerBoard(raw,K,T)
    initial=tuple(sorted(board.members))
    events=[]
    for t,ln in enumerate(board.commands,1):
        op,r,c,*args=map(int,ln.split())
        a=point(r,c);A=board.comp[a]
        if op==1:
            k,=args
            require(0<=k<K,"tube")
            events.append((t,"add",A,len(board.members[A]),k))
        elif op==2:
            require(not args,"serve token")
            events.append((t,"serve",A))
        elif op==4:
            b=point(*args);B=board.comp[b]
            board.toggle(a,b,t)
            if A!=B:
                events.append((t,"merge",A,B,board.comp[a]))
            elif board.comp[a]!=board.comp[b]:
                L,R=board.comp[a],board.comp[b]
                events.append((t,"split",A,L,R,len(board.members[L]),len(board.members[R])))
        else:
            require(False,"unsupported operation")
    require(sum(e[1]=="serve" for e in events)==H,"serve count")
    return initial,events,len(board.commands)


def vol_record(x):return float(x).hex()


def model(raw,colors,goals,T,D,source="parsed",watch=()):
    # Reestablish exact dry/pure Q20 structural guard independently.
    exact=exact_replay(raw,colors,goals,T,D)
    C=tuple(tuple(from_int(v,source) for v in c) for c in colors)
    Y=tuple(tuple(from_int(v,source) for v in y) for y in goals)
    initial,events,O=topology(raw,len(C),T,len(goals))
    assert O==exact["O"]
    memo={i:BoundWell.zero() for i in initial}
    V=H=0
    E=Z
    focus={}
    for i,tag,*arg in events:
        details=[]
        if tag=="add":
            A,cap,k=arg
            old=memo[A]
            # Exact integer floor is zero from exact_replay. Independently the
            # official-bit volume must satisfy this generous additive scope.
            require(0<=old.vol<=F(1,2),"floating inlet not within dry guard")
            w=rn(cap-old.vol)
            take=min(ONE,w)
            require(take>=0,"negative official injection")
            total=rn(old.vol+take)
            vol=F(cap) if w<=1 else total
            # cap==1 and old<=1/2 implies RN(old+RN(1-old))==1.
            # cap>=2 belongs to the uncapped branch.
            require(vol==total and vol>=1,"uncertified saturated denominator")
            memo[A]=BoundWell(vol,tuple(join(total,m,as_flux(take,p))
                                    for m,p in zip(old.m,C[k])))
            V+=1
            details=[old,memo[A]]
        elif tag=="serve":
            A,=arg
            old=memo[A]
            col=old.at_serve()
            d0,d1,d2=(square_lohi(sub_lohi(c,t)) for c,t in zip(col,Y[H]))
            d=sqrt_lohi(add_lohi(add_lohi(d0,d1),d2))
            E=add_lohi(E,d)
            memo[A]=old.copy_colour(max(ZERO,rn(old.vol-ONE)))
            H+=1
            details=[old,memo[A]]
            if i in watch:
                focus[i]={"colour_boxes":[[vol_record(p.lo),vol_record(p.hi)] for p in col]}
        elif tag=="merge":
            A,B,J=arg
            a,b=memo.pop(A),memo.pop(B)
            v=rn(a.vol+b.vol)
            memo[J]=BoundWell(v,tuple(join(v,x,y) for x,y in zip(a.m,b.m)))
            details=[a,b,memo[J]]
        else:
            A,L,R,a,b=arg
            old=memo.pop(A)
            # Preserve source's multiplication THEN division and copy colors.
            left=rn(rn(old.vol*a)/(a+b))
            right=rn(rn(old.vol*b)/(a+b))
            memo[L]=old.copy_colour(left)
            memo[R]=old.copy_colour(right)
            details=[old,memo[L],memo[R]]
        if i in watch:
            row=focus.setdefault(i,{})
            row.update(kind=tag,vol=[vol_record(w.vol) for w in details],
                mass_boxes=[[[vol_record(m.lo),vol_record(m.hi)] for m in w.m] for w in details])
    assert V==exact["V"] and H==exact["H"]
    R=Ball(rn(10000*E.lo),rn(10000*E.hi))
    base=1+D*(V-H)
    low=base+integer_round_away(R.lo)
    high=base+integer_round_away(R.hi)
    # Exact difference interval from two independently constrained error terms.
    a0,a1=exact["cum_sqrt_bounded"]
    Exact_den=200*10**12
    delta_lo=down(R.lo-F(a1,Exact_den))
    delta_hi=up(R.hi-F(a0,Exact_den))
    matching=low==high==exact["mathematical_lo"]==exact["mathematical_hi"]
    return dict(out=exact,source=source,pinned_model=True,score=[low,high],
                machine_scaled_error_exact=[str(R.lo),str(R.hi)],
                discrepancy_scaled_enclosure_hex=[vol_record(delta_lo),vol_record(delta_hi)],
                mathematical_and_machine_model_agree=matching,focus=focus)


def concrete_reference(raw,colors,targets,T,D,source,watch=()):
    """Independent binary64 scalar translation; no use of this as a certificate.
    The official positive-sum division is here only as the direct reference.
    """
    initial,ev,O=topology(raw,len(colors),T,len(targets))
    def pigment(x):
        if source=="generator":return float(x)*1e-5
        require(source=="parsed","concrete input origin")
        return float(f"{x//100000}.{x%100000:05}")
    C=[[pigment(x) for x in p] for p in colors]
    Y=[[pigment(x) for x in p] for p in targets]
    black=(0.0,0.0,0.0)
    Well={i:(0.0,black) for i in initial}

    def combine(a,b):
        n=a[0]+b[0]
        if n<=0:return n,black
        return n,tuple((a[0]*x+b[0]*y)/n for x,y in zip(a[1],b[1]))

    E=0.0
    V=H=0
    patches={}
    for i,op,*arg in ev:
        sample=None
        if op=="add":
            A,cap,k=arg
            a=Well[A]
            w=float(cap)-a[0]
            n,c=combine(a,(w if w<=1.0 else 1.0,C[k]))
            Well[A]=(float(cap) if w<=1.0 else n,c)
            states=[a,Well[A]]
            V+=1
        elif op=="serve":
            A,=arg
            a=Well[A]
            require(a[0]>=1.0-1e-6,"concrete invalid serve")
            v0,v1,v2=(x-y for x,y in zip(a[1],Y[H]))
            E+=sqrt((v0*v0+v1*v1)+v2*v2)
            Well[A]=(max(0.0,a[0]-1.0),a[1])
            states=[a,Well[A]]
            sample=a[1]
            H+=1
        elif op=="merge":
            A,B,J=arg
            a,b=Well.pop(A),Well.pop(B)
            Well[J]=combine(a,b)
            states=[a,b,Well[J]]
        else:
            A,L,R,a,b=arg
            v,c=Well.pop(A)
            Well[L]=(v*a/(a+b),c)
            Well[R]=(v*b/(a+b),c)
            states=[(v,c),Well[L],Well[R]]
        if i in watch:
            patches[i]=dict(vol=[v.hex() for v,p in states],
                            mass=[[(F.from_float(v)*F.from_float(q)) for q in p] for v,p in states],
                            colour=sample)
    return dict(O=O,V=V,H=H,score=1+D*(V-H)+integer_round_away(F.from_float(10000.0*E)),
                error=F.from_float(10000.0*E),patches=patches)
