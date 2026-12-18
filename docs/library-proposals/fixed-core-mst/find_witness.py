import itertools,math,random,json
N=12;K=6
masks=[sum(1<<x for x in r)for r in itertools.combinations(range(N),K)]
full=(1<<N)-1; rng=random.Random(45126)
def mst(M,d):
 v=[x for x in range(N) if M>>x&1];p={u:u for u in v}
 def f(x):
  while p[x]!=x:x=p[x]
  return x
 c=0
 for w,u,t in sorted((d[u][t],u,t)for u,t in itertools.combinations(v,2)):
  a,b=f(u),f(t)
  if a!=b:p[a]=b;c+=w
 return c
for i in range(120):
    xy=[(rng.randrange(51),rng.randrange(51))for _ in range(N)]
    d=[[math.isqrt((x-a)**2+(y-b)**2) for a,b in xy]for x,y in xy]
    C={M:mst(M,d)for M in masks}
    val={x:C[x]+C[x^full]for x in masks}
    optimum=min(val.values())
    for M in masks:
        if val[M]<=optimum or not M&1:continue
        # Keep one old city in its old group on both sides (same algorithm constraint).
        B=min(x for x in range(N)if not M>>x&1)
        cand={m:v for m,v in val.items()if m&1 and not m>>B&1}
        old=val[M]
        best1=min(v for x,v in cand.items()if (x^M).bit_count()<=2)
        best2=min(v for x,v in cand.items()if (x^M).bit_count()<=4)
        new=min(cand,key=lambda x:(cand[x],x))
        if best1==best2==old and cand[new]<old:
            report=dict(points=xy,old_mask=M,reachable_best_mask=new,old=old,one=best1,two=best2,
                        arbitrary=cand[new],moved=(new^M).bit_count(),fixed_cores=[0,B],tries=i+1)
            print(json.dumps(report,indent=2));raise SystemExit
raise ValueError('No result')
