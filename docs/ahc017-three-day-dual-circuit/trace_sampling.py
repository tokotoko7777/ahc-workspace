"""Conditional root-sampling diagnostic on already traced development moves only."""
from pathlib import Path
import csv,json,random,statistics,sys
w=Path(sys.argv[1]); diagnostic=Path(sys.argv[2]);out=Path(sys.argv[3])
stat={}; poses={}
for a in csv.reader(diagnostic.open()):
    if a[0]=='case': continue
    tag=a[0];n,m,d,k,days,edges,train,uniform,real=map(int,a[2:11]); delta=list(map(int,a[11:]))
    assert n==len(delta) and sum(delta)==real and train<0
    stat.setdefault(tag,[]).append((delta,train,real))
    if tag not in poses:
        s=(w/'dev'/'in'/(tag+'.txt')).read_text().splitlines()[1+m:]
        poses[tag]=tuple(tuple(map(int,text.split())) for text in s)
        assert len(poses[tag])==n
def metric(x, y):
    return (x[0]-y[0])**2+(x[1]-y[1])**2
def primary(xy):
    q=[min(range(len(xy)),key=lambda i:metric(xy[i],(500,500)))]
    nearest=[metric(xy[i],xy[q[0]]) for i in range(len(xy))]
    for k in range(19):
        u=max((i for i in range(len(xy)) if i not in q),key=lambda i:nearest[i]);q.append(u)
        nearest=[min(d,metric(xy[i],xy[u])) for i,d in enumerate(nearest)]
    for _ in range(4):
        groups=[[] for z in q]
        for i in range(len(xy)):
            z=min(range(len(q)),key=lambda j:metric(xy[i],xy[q[j]]));groups[z].append(i)
        for z, a in enumerate(groups):
            assert a
            mass=len(a); sx=sum(xy[i][0] for i in a);sy=sum(xy[i][1] for i in a)
            q[z]=min(a,key=lambda i:(xy[i][0]*mass-sx)**2+(xy[i][1]*mass-sy)**2)
    return q
def weighted_width(xy,old,k):
    n=len(xy); free=[i for i in range(n) if i not in old]
    first=max(free,key=lambda i:min(metric(xy[i],xy[j]) for j in old));q=[first]
    near=[metric(xy[i],xy[first]) for i in range(n)]
    for _ in range(k-1):
        z=max((i for i in free if i not in q),key=lambda i:near[i]);q.append(z)
        near=[min(d,metric(xy[i],xy[z])) for i,d in enumerate(near)]
    weights=[0]*len(q)
    for i in range(n):weights[min(range(len(q)),key=lambda j:metric(xy[i],xy[q[j]]))]+=1
    return tuple(zip(q,weights))
def morton(p):
    def unfold(i):
        return sum((1<<(2*k)) for k in range(10) if i&(1<<k))
    x,y=p
    return unfold(x)+2*unfold(y)
def assess(orders):
    total=good=bad=0
    for case, rows in stat.items():
        places=orders[case]
        for delta,train,real in rows:
            first=sum(delta[r]*wt for r,wt in places)
            if first+train<0:total+=real
            else:
                good+=real<0;bad+=real>0
    return total,bad,good
old={case:primary(xy) for case,xy in poses.items()}
free={case:sorted((i for i in range(len(xy)) if i not in old[case]),key=lambda j:morton(xy[j])) for case,xy in poses.items()}
rng=random.Random(8229711)
def choose(mode,k):
    result={}
    for case, pool in free.items():
        n=len(poses[case])
        if mode=='uniform':
            result[case]=tuple((r,n/k) for r in rng.sample(pool,k))
        else:
            groups=[pool[len(pool)*i//k:len(pool)*(i+1)//k] for i in range(k)]
            result[case]=tuple((rng.choice(g),len(g)*n/len(pool)) for g in groups)
    return result
history=[]
for k in (6,12,20):
    for mode in ('uniform','morton'):
        scores=[assess(choose(mode,k)) for _ in range(240)]
        vals=list(zip(*scores))
        history.append(dict(mode=mode,size=k,replicates=len(scores),means=list(map(statistics.mean,vals)),
           medians=list(map(statistics.median,vals)),true_delta_interval=[sorted(vals[0])[11],sorted(vals[0])[-12]]))
    history.append(dict(mode='deterministic_voronoi_FPF',size=k,totals=assess({a:weighted_width(xy,old[a],k) for a,xy in poses.items()})))
out.write_text(json.dumps(dict(total_moves=sum(map(len,stat.values())),cases=len(stat),baseline_true_delta=sum(u for rs in stat.values() for _,_,u in rs),
  diagnostics_only=True,columns=['kept_exact_delta','rejected_bad','rejected_good'],conditions=history),indent=2)+'\n')
