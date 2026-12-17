"""Independent component simulation using bitset flood, with tracked pigment amounts."""
import math

def replay_rgb(raw,out):
    r=list(map(float,raw.split()))
    n,k,h,T,D=map(int,r[:5])
    colors=list(zip(r[5::3],r[6::3],r[7::3],strict=True))
    assert len(colors)==k+h
    tube,target=colors[:k],colors[k:]
    data=out.splitlines()
    walls=[list(map(int,z.split())) for z in data[:2*n-1]]
    assert len(walls)==2*n-1 and all(set(v)<={0,1} and len(v)==(n-1 if i<n else n) for i,v in enumerate(walls))
    steps=[1,-1,n,-n]; shiftR=shiftL=shiftD=shiftU=0
    for y in range(n):
        for x in range(n):
            u=y*n+x
            if x+1<n and not walls[y][x]:
                shiftR|=1<<u;shiftL|=1<<(u+1)
            if y+1<n and not walls[n+y][x]:
                shiftD|=1<<u;shiftU|=1<<(u+n)
    def flood(u):
        reached=f=1<<u
        while f:
            f=(((f&shiftR)<<1)|((f&shiftL)>>1)|((f&shiftD)<<n)|((f&shiftU)>>n))&~reached
            reached|=f
        return reached
    def ids(bits):
        while bits:
            x=bits&-bits;yield x.bit_length()-1;bits^=x
    part=[-1]*(n*n)
    comp=[0]*(n*n); vol=[0.]*(n*n); pigment=[(0.,0.,0.)]*(n*n); size=[0]*(n*n)
    for z in range(n*n):
        if part[z]>=0:continue
        c=flood(z);comp[z]=c;size[z]=c.bit_count()
        for u in ids(c):part[u]=z
    ops=data[2*n-1:];assert len(ops)<=T
    err=waste=0.;serv=pours=merges=splits=fracs=removed=0
    deliveries=[]
    for line in ops:
        action,r,c,*extra=map(int,line.split())
        assert 0<=r<n and 0<=c<n
        u=r*n+c;a=part[u]
        if action==1:
            assert len(extra)==1 and 0<=extra[0]<k
            amt=min(1.,size[a]-vol[a]);assert amt>=-1e-9
            p=pigment[a];q=tube[extra[0]]
            vol[a]+=amt;pigment[a]=(p[0]+amt*q[0],p[1]+amt*q[1],p[2]+amt*q[2])
            pours+=1;waste+=1.-amt
        elif action==2 or action==3:
            old=vol[a];assert not extra
            if action==2:
                assert serv<h and old>=1.-1e-6
                q=pigment[a]
                rgb=(q[0]/old,q[1]/old,q[2]/old)
                deliveries.append(rgb)
                err+=math.dist(rgb,target[serv]);serv+=1
            else:
                removed+=1
                if old<=0.:continue
                q=pigment[a]
                rgb=(q[0]/old,q[1]/old,q[2]/old)
            left=max(0.,old-1.);vol[a]=left;pigment[a]=(rgb[0]*left,rgb[1]*left,rgb[2]*left)
        else:
            assert action==4 and len(extra)==2
            y,x=extra
            assert 0<=y<n and 0<=x<n and abs(y-r)+abs(x-c)==1
            v=y*n+x;b=part[v]
            if u>v:u,v=v,u
            ub=1<<u;vb=1<<v
            if v-u==1:
                opening=not shiftR&ub;shiftR^=ub;shiftL^=vb
            else:
                assert v-u==n
                opening=not shiftD&ub;shiftD^=ub;shiftU^=vb
            if opening:
                if a==b:continue
                # Keep the larger component's root and re-label only the smaller side.
                if size[a]<size[b]:a,b=b,a
                A=comp[a];B=comp[b];assert not A&B
                for i in ids(B):part[i]=a
                comp[a]=A|B;size[a]+=size[b];vol[a]+=vol[b]
                p=pigment[a];q=pigment[b];pigment[a]=(p[0]+q[0],p[1]+q[1],p[2]+q[2])
                comp[b]=0;size[b]=0;vol[b]=0.;pigment[b]=(0.,0.,0.);merges+=1
            else:
                assert a==b
                c=flood(u)
                if c&vb:continue
                assert c&comp[a]==c
                d=comp[a]^c
                if not c>>a&1:c,d=d,c
                assert d
                b=(d&-d).bit_length()-1
                assert not comp[b] and b!=a
                for i in ids(d):part[i]=b
                x=c.bit_count();y=d.bit_count()
                lum=x/(x+y);other=1.-lum
                z=vol[a];pa=z*lum;pb=z*other
                q=pigment[a]
                pigment[a]=(q[0]*lum,q[1]*lum,q[2]*lum);pigment[b]=(q[0]*other,q[1]*other,q[2]*other)
                comp[a]=c;comp[b]=d;size[a]=x;size[b]=y;vol[a]=pa;vol[b]=pb
                splits+=1;fracs+=abs(pa-round(pa))>1e-10 or abs(pb-round(pb))>1e-10
    assert serv==h
    final=sum(vol)
    if not removed:assert abs(final-(pours-h-waste))<1e-7
    return (1+D*(pours-h)+math.floor(1e4*err+.5),pours,len(ops),merges,splits,fracs,removed,waste,final,err),tuple(deliveries)
