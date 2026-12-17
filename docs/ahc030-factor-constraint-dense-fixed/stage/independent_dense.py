"""Raw-translation exact integer check; no packed-radix transforms or masks from C++."""
import argparse,csv,math,subprocess,time
from pathlib import Path

def model(pub,when,member):
    t=iter(pub.decode().split())
    n,m,eps=int(next(t)),int(next(t)),float(next(t))
    N=n*n;place=[];cover=[]
    for _ in range(m):
        d=int(next(t));sh=[(int(next(t)),int(next(t))) for _ in range(d)]
        height=1+max(y for y,x in sh);width=1+max(x for y,x in sh)
        ps=[];cv=[0]*N
        for dy in range(n-height+1):
            for dx in range(n-width+1):
                site=len(ps);b=0
                for y,x in sh:
                    c=(y+dy)*n+x+dx;b|=1<<c;cv[c]|=1<<site
                ps.append(b)
        place.append(ps);cover.append(cv)
    D=int(next(t));assert 0<when<=D
    obs={};allowed=[(1<<len(p))-1 for p in place]
    for k in range(when):
        i,r=int(next(t)),int(next(t));assert i not in obs;obs[i]=r
        while True:
            change=False
            for cell,q in sorted(obs.items()):
                inc=[a & row[cell] for a,row in zip(allowed,cover)]
                lo=sum(a==b for a,b in zip(allowed,inc))
                hi=sum(bool(x) for x in inc)
                assert lo<=q<=hi
                if lo!=hi and q in (lo,hi):
                    for u,x in enumerate(inc):
                        b=allowed[u]
                        if 0<x and x!=b:
                            allowed[u]=x if q==hi else b^x
                            assert allowed[u]
                            change=True
            if not change:break
    cons=[]
    for cell,q in sorted(obs.items()):
        inc=[a & row[cell] for a,row in zip(allowed,cover)]
        lo=sum(a==b for a,b in zip(allowed,inc))
        group={i for i,(a,b) in enumerate(zip(allowed,inc)) if b and a!=b}
        if group&member:
            assert group<=member
            cons.append((cell,q-lo))
    target=tuple(r for c,r in cons)
    fields=sorted(member)
    atom=[]
    for f in fields:
        q=allowed[f];acc={}
        while q:
            j=(q&-q).bit_length()-1;q^=1<<j
            a=place[f][j]
            k=tuple((a>>c)&1 for c,r in cons)
            if k not in acc:acc[k]=([j],a,a)
            else:
                v,P,A=acc[k]
                v.append(j);acc[k]=(v,P|a,A&a)
        atom.append(list(acc.items()))
    return place,allowed,fields,target,atom

def exact(target,atom):
    root=(0,)*len(target)
    forward=[{root:(1,0,0)}];arc=[]
    for Q in atom:
        dst={};A=[]
        for u,(n,P,S) in forward[-1].items():
            for j,(m,(v,V,R)) in enumerate(Q):
                q=tuple(x+y for x,y in zip(u,m))
                if any(q0>t0 for q0,t0 in zip(q,target)):continue
                a,Pb,Ab=dst.get(q,(0,0,0))
                if not a:Ab=S|R
                else:Ab&=S|R
                dst[q]=(a+n*len(v),Pb|P|V,Ab)
                A.append((u,q,j))
        forward.append(dst);arc.append(A)
    count,P,A=forward[-1][target]
    fback={target:1};posterior=[]
    for i in range(len(atom)-1,-1,-1):
        out=[0]*len(atom[i]);down={}
        for up,dest,j in arc[i]:
            w=fback.get(dest,0)
            if w:
                out[j]+=w*forward[i][up][0]
                down[up]=down.get(up,0)+w*len(atom[i][j][1][0])
        posterior.append(out);fback=down
    assert fback[root]==count
    return count,P,A,list(reversed(posterior)),sum(map(len,arc))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('audit',type=Path);p.add_argument('tape_root',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--binary',type=Path,default=Path('bin/ref-dump'))
    a=p.parse_args()
    picked={}
    for r in csv.DictReader(a.audit.open(),delimiter='\t'):
        if r['dense_complete']=='1' and r['mitm_complete']=='0':
            key=(r['seed'],r['graph_hash'])
            if key not in picked:picked[key]=r
    with a.output.open('x') as f:
        print('cohort\tcase\tseed\tmode\tdrill\tcomp\tgraph_hash\tcount_exact\tpossible_cells\tforced_cells\tplacement_rows\ttransitions\tseconds',file=f,flush=True)
        for r in picked.values():
            pub=(a.tape_root/r['cohort']/f"{r['case']}.{r['mode']}.pub").read_bytes()
            conf=subprocess.run([a.binary,r['drill'],r['component']],input=pub,capture_output=True,check=True,timeout=5)
            line=conf.stdout.decode().splitlines()
            C,P,S=float(line[0]),int(line[1],2),int(line[2],2)
            n,*fields=map(int,line[3].split());assert n==len(fields)
            start=time.perf_counter()
            place,known,field,T,group=model(pub,int(r['drill']),set(fields))
            num,poss,certain,mass,steps=exact(T,group)
            assert math.isclose(C,num,rel_tol=1e-12) and (P,S)==(poss,certain)
            per=0
            for i,data in enumerate(line[4:]):
                f0,d,*values=data.split();j=int(f0);assert j==field[i] and int(d)==len(place[j])==len(values)
                ref=[None]*int(d)
                for j0,(_, (sites,_,_)) in enumerate(group[i]):
                    prob=mass[i][j0]
                    for site in sites:ref[site]=prob
                for k,(x,y) in enumerate(zip(values,ref)):
                    x=float(x)
                    if y is None:assert x==-1. and not (known[j]>>k&1)
                    else:assert (x>0.)==(y>0) and math.isclose(x,y,rel_tol=1e-12,abs_tol=1e-12)
                per+=sum(z is not None for z in ref)
            print(r['cohort'],r['case'],r['seed'],r['mode'],r['drill'],r['component'],r['graph_hash'],num,poss.bit_count(),certain.bit_count(),per,steps,f'{time.perf_counter()-start:.6f}',sep='\t',file=f,flush=True)
    print('real_unique_rescues=',len(picked))
if __name__=='__main__':main()
