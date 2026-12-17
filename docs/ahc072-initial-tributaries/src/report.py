#!/usr/bin/env python3
import collections,csv,sys
a=collections.defaultdict(dict)
for r in csv.DictReader(open(sys.argv[1])):
    a[(r["kind"],r["file"])][int(r["arm"])]=r
assert len(a)==11 and all(len(r)==4 for r in a.values())
for subset,size in (("ordinary",5),("dense",6)):
    group=[r for (k,_),r in a.items() if k==subset]
    assert len(group)==size
    print(subset,"eligible",sum(int(r[0]["size_a"])>0 for r in group))
    for arm in range(4):
        z=[r[arm]for r in group]
        print(arm,{k:sum(int(r[k])for r in z)for k in ("prefix","moves","offers","legal","bfs","states","edges","arm_cpu_us")})
for cap in (2,3):
    data={}
    for k in ("ordinary","dense"):
        g=[(r,min(int(r[j]["prefix"])for j in (0,1))-int(r[cap]["prefix"]))for (t,_),r in a.items()if t==k]
        n=sum(z for r,z in g); f=sum(z>0 for r,z in g); ties=sum(z==0 for r,z in g)
        ex=n-max(z for r,z in g);worst=max(0,-min(z for r,z in g))
        print("arm",cap,k,"net",n,"wins/ties/losses",f,ties,len(g)-f-ties,"no_best",ex,"worst",worst)
        data[k]=(n,f,ex,worst)
    aa,bb=data.values()
    print("fixed_gate",cap,aa[0]>=-2 and bb[0]>=8 and bb[1]>=3 and bb[2]>0 and max(aa[-1],bb[-1])<=4)
