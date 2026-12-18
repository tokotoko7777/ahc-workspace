from run import H,trial
import json,os,sys,fcntl,time
from pathlib import Path
lock=Path(sys.argv[1]);os.sched_setaffinity(0,{6})
a=json.loads((H/"AUDIT.json").read_bytes())["results"]
p=json.loads((H/"PROFILE_FIRST15.json").read_bytes())
assert len(a)==16 and len(p["results"])==15
i=15
expected=a[i]["reference"];results=[];pairs=[]
for seq in ([1,0],[0,2]):
    with lock.open('r') as lk:
        st=os.fstat(lk.fileno());assert (st.st_dev,st.st_ino)==(65040,1222241)
        fcntl.flock(lk,fcntl.LOCK_EX)
        t=time.perf_counter()
        for m in seq:
            _,r=trial(i,m,False)
            assert r["whole_sha"]==expected["whole_sha"]
            assert {k:v for k,v in r["work"].items() if k!="trajectory"}=={
                k:v for k,v in expected["work"].items() if k!="trajectory"}
            results.append(r)
        wall=time.perf_counter()-t
    assert wall<8
    pairs.append(float(wall))
p["results"].append(dict(id=i,order=[1,0,0,2],results=results,wall_s=max(pairs),pair_wall_s=pairs))
(H/"PROFILE.json").write_text(json.dumps(p,indent=2,sort_keys=True)+'\n')
print(i,pairs,[r["total_cpu"] for r in results])
