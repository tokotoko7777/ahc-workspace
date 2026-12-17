"""Exact distinct final support sets and follow-up dig decision trees on small public tapes."""
from functools import lru_cache
import argparse,csv,hashlib,json,itertools,math
from pathlib import Path
from collections import defaultdict
from independent_dense import model

def support(bits):
    a=0
    for z in bits:a|=z
    return a

def worlds(places,field,target,group,bound):
    out=[];cnt=[0]*len(target);picks=[0]*len(field)
    def visit(i):
        if len(out)>bound:return
        if i==len(field):
            if tuple(cnt)==target:
                for row in itertools.product(*picks):
                    bits=tuple(places[f][k] for f,k in zip(field,row))
                    out.append((row,bits,support(bits)))
                    if len(out)>bound:return
            return
        for b,(s,P,A) in group[i]:
            if any(x+y>t for x,y,t in zip(cnt,b,target)):continue
            for k,x in enumerate(b):cnt[k]+=x
            picks[i]=s;visit(i+1)
            for k,x in enumerate(b):cnt[k]-=x
    visit(0)
    return out if len(out)<=bound else []

def pick(w,place,domain,fields,n,obs):
    area=n*n;sets=[x[2] for x in w]
    sup=0;all0=(1<<area)-1
    for q in sets:sup|=q;all0&=q
    old=-1;weighted=-1;best=0.;hi0=0.
    for i in range(area):
        if i in obs:continue
        p=[]
        for j in fields:
            s=[x for k,x in enumerate(place[j]) if domain[j]>>k&1]
            p.append(sum(x>>i&1 for x in s)/len(s))
        lo=sum(x==1. for x in p);hi=sum(x>0. for x in p)
        if lo==hi:continue
        z=sum(a*(1-a) for a in p)*(1.18 if not lo else 1.)
        if z>best:best=z;old=i
        b=[sum(entry[1][j]>>i&1 for entry in w)/len(w) for j in range(len(fields))]
        z=sum(a*(1-a) for a in b)*(.85 if all0>>i&1 else 1.25 if sup>>i&1 else .70)
        if z>hi0:hi0=z;weighted=i
    return old,weighted

def make_opt(w,n):
    supp=[q[2] for q in w];cells=[]
    for z in range(n*n):
        d=defaultdict(int)
        for i,(_,bits,S) in enumerate(w):d[sum(p>>z&1 for p in bits)]|=1<<i
        if len(d)>1:
            rr=sorted(d.values())
            if not rr in cells:cells.append(rr)
    @lru_cache(None)
    def finish(u):
        states=[supp[i] for i in range(len(w)) if u>>i&1]
        if len(set(states))<=1:return (0,0.)
        best=len(w);mean=float(len(w));k=u.bit_count();used=set()
        for test in cells:
            z=tuple(sorted(p&u for p in test if p&u))
            if len(z)<2 or z in used:continue
            used.add(z)
            d=[finish(p) for p in z]
            best=min(best,1+max(a for a,b in d))
            mean=min(mean,1+sum(p.bit_count()*b for p,(a,b) in zip(z,d))/k)
        return best,mean
    return finish

def bits_stats(w):
    if not w:return 0,0,0,set()
    any0=0;all0=w[0][2];unique=set()
    for _,_,s in w:all0&=s;any0|=s;unique.add(s)
    return any0,all0,any0^all0,unique

def metrics(w,q,n,opt):
    a=defaultdict(list);dec=defaultdict(int)
    for j,(_, t,_) in enumerate(w):
        r=sum(s>>q&1 for s in t);a[r].append(w[j]);dec[r]|=1<<j
    ys=[]
    for k,z in sorted(a.items()):
        p,s,d,unique=bits_stats(z);cx,ce=opt(dec[k]) if opt else (-1,-1.)
        h=hashlib.sha256(','.join(hex(v) for v in sorted(unique)).encode()).hexdigest()
        ys.append(dict(reply=k,worlds=len(z),classes=len(unique),uncertain=d.bit_count(),worst=cx,mean=ce,
                       may=hex(p),must=hex(s),class_hash=h))
    return (max(g['classes'] for g in ys),sum(g['classes']*g['worlds'] for g in ys)/len(w),
        max(g['uncertain'] for g in ys),sum(g['uncertain']*g['worlds'] for g in ys)/len(w),
        max(g['worst'] for g in ys),sum(g['mean']*g['worlds'] for g in ys)/len(w),ys)

def toy():
    def square(y,x):return sum(1<<((y+a)*10+x+b) for a in (0,1) for b in (0,1))
    fixed=square(8,8)
    def w(x):
        return [((),(fixed,square(y,c)),fixed|square(y,c)) for y,c in x]
    a=w([(0,0),(0,1),(0,2),(0,3)]);b=w([(0,0),(0,3),(4,0),(4,3)])
    assert len(bits_stats(a)[3])==len(bits_stats(b)[3])==4
    assert make_opt(a,10)(15)==(2,2.)
    assert make_opt(b,10)(15)==(3,2.25)
    return [[hex(v[2]) for v in a],[hex(v[2]) for v in b]]

def main():
    p=argparse.ArgumentParser()
    p.add_argument('output',type=Path);p.add_argument('tapes',nargs='+',type=Path)
    a=p.parse_args();sample=[2,4,6,9,13,18,24,31,40,55]
    a.output.mkdir(parents=True,exist_ok=False)
    total=0;used=0
    with (a.output/'results.tsv').open('w') as f,(a.output/'by-response.jsonl').open('w') as jf:
        print('cohort\tcase\tseed\tdrill\tworlds\tclasses_before\tplain\tweighted\t'
              'old_worst_classes\told_mean_classes\told_worst_uncertain\told_mean_uncertain\told_worst_more_digs\told_mean_more_digs\t'
              'new_worst_classes\tnew_mean_classes\tnew_worst_uncertain\tnew_mean_uncertain\tnew_worst_more_digs\tnew_mean_more_digs\t'
              'same_reply_equal_count_different_shapes',file=f,flush=True)
        jf.write(json.dumps(dict(toy_same_classes=toy(),worst=[2,3],expect=[2,2.25]))+'\n')
        for t in a.tapes:
            for r in csv.DictReader((t/'scores.tsv').open(),delimiter='\t'):
                if r['mode']!='0':continue
                data=(t/f"{r['case']}.0.pub").read_bytes()
                head=data.splitlines();n,M,e=head[0].split();n=int(n);M=int(M)
                D=int(head[M+1]);ds=[int(v.split()[0]) for v in head[M+2:]]
                assert len(ds)==D
                for z in sorted(set([x for x in sample if x<=D]+[D])):
                    total+=1
                    pl,dom,fi,T,gr=model(data,z,set(range(M)))
                    work=math.prod(dom[i].bit_count() for i in fi)
                    if work>60000:continue
                    w=worlds(pl,fi,T,gr,3000)
                    if not w or len(bits_stats(w)[3])<2:continue
                    q0,q1=pick(w,pl,dom,fi,n,set(ds[:z]))
                    if q0<0 or q1<0:continue
                    used+=1
                    opt=make_opt(w,n) if len(w)<=16 else None
                    x=metrics(w,q0,n,opt);y=metrics(w,q1,n,opt)
                    contrast=0
                    for row in x[-1]:
                        for rt in y[-1]:
                            contrast+=int(row['reply']==rt['reply'] and row['classes']==rt['classes'] and row['class_hash']!=rt['class_hash'])
                    print(t.name,r['case'],r['seed'],z,len(w),len(bits_stats(w)[3]),q0,q1,*x[:-1],*y[:-1],contrast,sep='\t',file=f,flush=True)
                    jf.write(json.dumps(dict(group=t.name,case=r['case'],seed=r['seed'],drill=z,old=x[-1],weighted=y[-1]))+'\n')
    print('small_snapshots_scanned=',total,'exact_nontrivial=',used)
if __name__=='__main__':main()
