"""After scoring: group-size arithmetic using only the first two public lines.
No per-vertex positions, estimated or true, participate in this report.
"""
from pathlib import Path
import csv,io
def table(pat):return {r['file']:r for f in sorted(Path('authentic/audit').glob(pat)) for r in csv.DictReader(f.open())}
a=table('cases-*.csv');u=table('diag-*.csv');assert len(u)==len(a)==3000
src=[]
for k,b in sorted(a.items()):
    with open('authentic/in/'+k+'.txt') as fp:
        n,m,Q,l,W=map(int,fp.readline().split())
        sizes=list(map(int,fp.readline().split()))
    assert n==800 and Q==400 and m==len(sizes)==int(b['m']) and l==int(b['l']) and sum(sizes)==n
    assert int(b['eligible_small'])==sum(3<=z<=l for z in sizes)
    assert int(u[k]['cover'])==sum(z for z in sizes if 2<=z<=l)
    big=sum(s-1 for s in sizes if s>l)
    src.append(dict(file=k,m=m,l=l,D=int(b['eligible_small']),big=big,total=n-m,early=int(u[k]['early']),Q=int(b['queries']),
                    gt3=int(100*int(b['candidate'])>103*int(b['incumbent'])),gt5=int(100*int(b['candidate'])>105*int(b['incumbent']))))
out=[]
for mlo,mhi in [(1,400),(1,49),(50,149),(150,299),(300,400)]:
    for llo,lhi in [(3,15),(3,6),(7,10),(11,15)]:
        z=[r for r in src if mlo<=r['m']<=mhi and llo<=r['l']<=lhi]
        t={x:sum(r[x] for r in z) for x in ('D','big','total','early','Q','gt3','gt5')}
        out.append(dict(m_min=mlo,m_max=mhi,l_min=llo,l_max=lhi,n=len(z),**t,
          big_edge_pct=round(100*t['big']/t['total'],3),early_per_case=round(t['early']/len(z),3),total_per_case=round(t['Q']/len(z),3),D_per_case=round(t['D']/len(z),3)))
f=io.StringIO();w=csv.DictWriter(f,fieldnames=list(out[0]),lineterminator='\n');w.writeheader();w.writerows(out)
p=Path('results/public-load.csv')
if p.is_file():assert p.read_text()==f.getvalue()
else:p.write_text(f.getvalue())
print(f.getvalue())
