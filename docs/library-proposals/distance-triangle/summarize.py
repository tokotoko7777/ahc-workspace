from pathlib import Path
import json,statistics
H=Path(__file__).resolve().parent
kernel=[]
for l in (H/'kernel'/'OUT.txt').read_text().splitlines():
    tag,*t=l.split()
    z=list(map(int,t))
    if tag=="scene":kernel.append((z,[]))
    else:
        assert tag=="arm" and z[0]==len(kernel[-1][1])
        kernel[-1][1].append(z[1])
assert len(kernel)==48 and all(len(x[1])==4 for x in kernel)
def kstat(s):
    cpu=[sum(x[1][a] for x in s)/1e9 for a in range(4)]
    return dict(cases=len(s),cpu_s=cpu,vector_vs_strong_scalar_pct=100*(cpu[3]/cpu[1]-1),
                vector_max_relative_pct=100*max(z[3]/z[1]-1 for _,z in s),
                vector_relative_wtl=[sum(z[3]<z[1] for _,z in s),sum(z[3]==z[1] for _,z in s),
                                     sum(z[3]>z[1] for _,z in s)])
ks={"all":kstat(kernel),"at_least128":kstat([r for r in kernel if r[0][2]>=128]),
    "N800":kstat([r for r in kernel if r[0][2]==800]),"below128":kstat([r for r in kernel if r[0][2]<128])}
for b in range(2):ks[f"bank{b}_high"]=kstat([r for r in kernel if r[0][0]==b and r[0][2]>=128])
f=json.loads((H/'fit'/'PROFILE.json').read_bytes())["results"]
q=json.loads((H/'fit'/'AUDIT.json').read_bytes())["results"]
assert len(f)==len(q)==16
for r,b in zip(f,q,strict=True):
    assert r['id']==b['id'] and len(r['results'])==4
    assert all(x['whole_sha']==b['reference']['whole_sha'] for x in r['results'])
def fstat(z):
    u={"cases":len(z),"max_short_lock_wall_s":max(r["wall_s"] for r in z)}
    for key in ["total_cpu","dense_s"]:
        cpu=[[statistics.mean(x[key] for x in r["results"] if x["mode"]==m) for m in range(3)] for r in z]
        sums=[sum(t[m] for t in cpu) for m in range(3)]
        aa=[abs(a-b) for r in z for a,b in [[x[key] for x in r["results"] if x["mode"]==0]]]
        u[key]=dict(cpu_s=sums,nested_vs_old=100*(sums[1]/sums[0]-1),
                    vector_vs_old=100*(sums[2]/sums[0]-1),vector_vs_nested=100*(sums[2]/sums[1]-1),
                    vector_worst_vs_old=100*max(v[2]/v[0]-1 for v in cpu),
                    vector_worst_vs_nested=100*max(v[2]/v[1]-1 for v in cpu),
                    A_A_sum_s=sum(aa),A_A_max_s=max(aa))
    return u
print(json.dumps(dict(kernel=ks,artificial_fit=dict(all=fstat(f),A=fstat(f[:8]),B=fstat(f[8:]),
                         N800=fstat([r for r in f if r["results"][0]["work"]["n"]==800]))),
                 indent=2,sort_keys=True))
