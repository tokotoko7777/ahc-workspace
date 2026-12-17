"""Offline re-score initially reassigned pairs and verify both exact questions actually issued."""
from pathlib import Path
from statistics import median
from verify_path_certificate import mst
import csv,sys,gzip,json,math
from hashlib import sha256
rows=[]
for fn in sys.argv[1:]:
    p=Path(fn);split=p.stem.split('-',1)[1]
    for r in csv.DictReader(p.open()):
        a=r['arm']
        if a!='reask':continue
        raw=Path('raw')/p.stem
        h=r['file']
        b=(Path('dev')/split/'in'/(h+'.txt')).read_bytes()
        assert sha256(b).hexdigest()==r['input_sha']
        out=gzip.decompress((raw/f'{h}-{a}.out.gz').read_bytes())
        assert sha256(out).hexdigest()==r['output_sha']
        info=gzip.decompress((raw/f'{h}-{a}.log.gz').read_bytes()).decode().splitlines()
        asks=[list(map(int,x.split()[2:])) for x in out.splitlines() if x.startswith(b'?')]
        n,m,Q,L,w=map(int,b.splitlines()[0].split())
        sizes=list(map(int,b.splitlines()[1].split()))
        xy=[tuple(map(int,z.split())) for z in b.splitlines()[n+2:]]
        used=set();commit=0;planned=0
        for x in info:
            if x.startswith('IQPAIRS '):
                tested,planned,pr,states,elapsed=map(int,x.split()[1:])
            if not x.startswith('IQREASK '):continue
            i,a,b,delta,count,*from_a=map(int,x.split()[1:])
            assert i<len(asks) and a!=b and not {a,b}&used
            used.update((a,b))
            A,B=set(asks[i-1]),set(asks[i]);A0=set(from_a);B0=A|B
            assert 3<=len(A)==sizes[a]==len(A0)<=L and not A&B
            assert A0<B0 and A0!=A
            B0-=A0
            assert 3<=len(B)==sizes[b]==len(B0)<=L
            def cost(C):return sum(z[2] for z in mst(C,xy))
            old=cost(A0)+cost(B0);new=cost(A)+cost(B)
            rows.append(dict(split=split,seed=r['seed'],file=h,ask1=i,ask2=i+1,group_a=a,group_b=b,na=len(A),nb=len(B),moved=len(A^A0),estimate=delta/count,before=old,after=new,gain=old-new))
            commit+=1
        assert commit==planned
if rows:
    with open('results/pair-events.csv','w') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
    d={}
    for k in sorted({r['split'] for r in rows}|{'ALL'}):
        z=[r for r in rows if r['split']==k or k=='ALL'];s=lambda q:sum(r[q] for r in z)
        d[k]=dict(n=len(z),predicted=s('estimate'),before=s('before'),after=s('after'),gain=s('gain'),W=sum(r['gain']>0 for r in z),L=sum(r['gain']<0 for r in z),median=median(r['gain'] for r in z),worst=min(r['gain'] for r in z))
    Path('results/pair-events.json').write_text(json.dumps(d,indent=2)+'\n')
    print(d)
