"""Blinded candidate picks from the settled fixed computation; exact query-value audit."""
import argparse,csv,math,subprocess
from collections import defaultdict
from pathlib import Path
from independent_dense import model
from tapes import Judge

def paths(target,groups):
    zero=(0,)*len(target);valid=[{zero}];all_arc=[]
    for G in groups:
        edge=[];nx=set()
        for u in valid[-1]:
            for j,(z,_) in enumerate(G):
                v=tuple(x+y for x,y in zip(u,z))
                if all(x<=y for x,y in zip(v,target)):
                    nx.add(v);edge.append((u,v,j))
        all_arc.append(edge);valid.append(nx)
    keep=[None]*len(groups);possible={target}
    for i in range(len(groups)-1,-1,-1):
        e=[t for t in all_arc[i] if t[1] in possible]
        keep[i]=e
        possible={t[0] for t in e}
    assert possible=={zero}
    return keep

def conditional(place,fields,target,group,arcs,cell):
    acc={(0,)*len(target):{0:(1,0,0)}}
    for i,opts in enumerate(group):
        j=fields[i];w={}
        for k,(_, (sites,_,_)) in enumerate(opts):
            tab={}
            for p in sites:
                z=place[j][p];v=(z>>cell)&1
                m,P,A=tab.get(v,(0,0,0))
                tab[v]=(m+1,P|z,(A&z) if m else z)
            w[k]=tab
        now=defaultdict(dict)
        for src,dst,option in arcs[i]:
            table=now[dst]
            for r,(am,ap,aa) in acc[src].items():
                for v,(bm,bp,ba) in w[option].items():
                    u=r+v
                    cm,cp,ca=table.get(u,(0,0,0))
                    table[u]=(cm+am*bm,cp|ap|bp,(ca&(aa|ba)) if cm else (aa|ba))
        acc=now
    return acc[target]

def audit(one,val):
    N=sum(t[0] for t in one.values());e=0.;h=0.;mu=0.;mu2=0.
    for q,(cnt,P,A) in one.items():
        p=cnt/N
        e+=p*(P^A).bit_count();h-=p*math.log2(p)
        mu+=q*p;mu2+=q*q*p
    assert val in one
    n,P,A=one[val]
    return N,h,e,mu2-mu**2,n/N,(P^A).bit_count()

def main():
    a=argparse.ArgumentParser()
    a.add_argument('audit',type=Path);a.add_argument('tape_root',type=Path);a.add_argument('output',type=Path)
    a.add_argument('--exe',default='bin/ref-dump')
    p=a.parse_args();seen=set();cases=[]
    for row in csv.DictReader(p.audit.open(),delimiter='\t'):
        if row['dense_complete']!='1' or row['mitm_complete']!='0':continue
        k=(row['seed'],row['graph_hash'])
        if k in seen:continue
        seen.add(k)
        if int(row['plain_pick'])<0 or int(row['weighted_pick'])<0:continue
        if row['plain_pick']==row['weighted_pick']:continue
        cases.append(row)
    with p.output.open('x') as f:
        print('cohort\tcase\tseed\tmode\tdrill\tcomponent\tgraph_hash\tposition_total\tbase_uncertainty\told_q\tdp_q\told_truth\tdp_truth\told_H\tdp_H\told_expected_bits\tdp_expected_bits\told_var\tdp_var\told_p_truth\tdp_p_truth\told_real_bits\tdp_real_bits',file=f,flush=True)
        for r in cases:
            pub=(p.tape_root/r['cohort']/f"{r['case']}.{r['mode']}.pub").read_bytes()
            dataA=pub.splitlines()[0].split()
            if int(dataA[1])!=int(r['fields']):continue
            conf=subprocess.run([p.exe,r['drill'],r['component']],input=pub,capture_output=True,check=True,timeout=4)
            L=conf.stdout.decode().splitlines()
            n,*fields=map(int,L[3].split());assert n==len(fields)
            init_count=float(L[0]);init_amb=(int(L[1],2)^int(L[2],2)).bit_count()
            data=(p.tape_root/r['cohort'].removeprefix('tape-')/'in'/f"{r['case']}.txt").read_bytes()
            actual=Judge(data)
            place,known,member,target,group=model(pub,int(r['drill']),set(fields));arc=paths(target,group)
            old=int(r['plain_pick']);new=int(r['weighted_pick'])
            x=audit(conditional(place,member,target,group,arc,old),actual.oil[old])
            y=audit(conditional(place,member,target,group,arc,new),actual.oil[new])
            assert x[0]==y[0] and math.isclose(x[0],init_count,rel_tol=1e-12)
            print(r['cohort'],r['case'],r['seed'],r['mode'],r['drill'],r['component'],r['graph_hash'],
                  x[0],init_amb,old,new,actual.oil[old],actual.oil[new],*(u for i in range(1,6) for u in (x[i],y[i])),sep='\t',file=f,flush=True)
if __name__=='__main__':main()
