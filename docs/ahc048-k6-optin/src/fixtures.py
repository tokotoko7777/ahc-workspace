import csv,hashlib,sys
from pathlib import Path
f=Path(sys.argv[1]);f.mkdir(exist_ok=False)
rows=[]
def frac(t):
    assert 0<=t<=100000
    return f'{t//100000}.{t%100000:05d}'
def case(tag,k,T,d,tubes,goals,elig):
    assert len(tubes)==k and len(goals)==1000
    a=(f'20 {k} 1000 {T} {d}\n'+''.join(' '.join(map(frac,v))+'\n' for v in tubes+goals)).encode()
    (f/(tag+'.txt')).write_bytes(a)
    rows.append(dict(case=tag,K=k,T=T,D=d,applicable=int(elig),sha256=hashlib.sha256(a).hexdigest()))
def stress(scale):
    colors=[(30*scale,0,0),(930*scale,0,0),(0,30*scale,0),(0,930*scale,0),(0,0,30*scale),(0,0,930*scale)]
    weights=[[5]*6]+[[(25 if i%6==j else 1) for j in range(6)] for i in range(999)]
    targ=[tuple(scale*(w[2*j]+31*w[2*j+1]) for j in range(3)) for w in weights]
    return colors,targ
U,V=stress(100)
case('six-wrap',6,16006,10,U,V,True)
case('six-below-boundary',6,16005,10,U,V,False)
U,V=stress(1)
case('six-material',6,16006,10000,U,V,True)
X=(37654,10305,21291)
case('six-identical',6,16006,73,[X]*6,[X]*1000,True)
P=[(16000,32000,0),(8000,16000,0),(8000,16000,0),(30000,60000,0),(21000,42000,0),(30000,60000,0)]
Y=[(0,0,0),(8000,16000,0),(30000,60000,0),(70000,95000,0)]*250
Y[128]=(13400,26800,0)
case('six-line',6,16006,120,P,Y,True)
for k,t in [(4,12004),(5,14005),(8,4000)]:
    own=[(2000+(19553*i)%93211,2000+(11703*i*i)%93211,1000+(6547*(i+1)*(i+2))%97111) for i in range(k)]
    tar=[tuple((own[i%k][j]*((i%19)+1)+own[(i*23+2)%k][j]*(19-i%19))//20 for j in range(3)) for i in range(1000)]
    case(f'outside-{k}',k,t,1200,own,tar,False)
with (f/'fixtures.csv').open('w') as q:
    w=csv.DictWriter(q,list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
