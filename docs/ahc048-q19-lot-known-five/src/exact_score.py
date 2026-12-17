"""Independent fixed recipe-to-colour arithmetic; no float-derived tape symbols."""
from decimal import Decimal,localcontext,ROUND_HALF_UP
def parse_input(data):
    ls=data.splitlines()
    N,K,H,T,D=map(int,ls[0].split())
    assert N==20 and 4<=K<=20 and H==1000 and 4000<=T<=64000 and 10<=D<=10000
    assert len(ls)==1+K+H
    values=[]
    for s in ls[1:]:
        y=tuple(Decimal(w.decode('ascii'))*100000 for w in s.split())
        assert len(y)==3 and all(w==int(w) and 0<=w<=100000 for w in y)
        values.append(tuple(map(int,y)))
    return (N,K,H,T,D),values[:K],values[K:]
def score(palette,targets,weights,V,D,q):
    assert len(weights)==len(targets)
    with localcontext() as ctx:
        ctx.prec=60
        s=Decimal(0); denom=q*100000
        for y,w in zip(targets,weights,strict=True):
            assert len(w)==len(palette) and sum(w)==q and all(v>=0 for v in w)
            r=[sum(w[c]*p[j] for c,p in enumerate(palette))-q*y[j] for j in range(3)]
            s+=Decimal(sum(a*a for a in r)).sqrt()/denom
        z=s*10000; n=int(z.to_integral_value(rounding=ROUND_HALF_UP))
        margin=abs(z-int(z)-Decimal('0.5'))
        assert margin>Decimal('1e-12')
        return dict(colour_E=str(s),colour_points=str(z),colour_rounded=n,
                    nearest_half_distance=str(margin),materials=D*(V-len(targets)),
                    absolute=1+D*(V-len(targets))+n)
