import fcntl,os,subprocess,sys,time
from pathlib import Path
os.sched_setaffinity(0,{6})
lock=Path(sys.argv[1])
for i in range(48):
    with lock.open("r") as l:
        st=os.fstat(l.fileno());assert (st.st_dev,st.st_ino)==(65040,1222241)
        fcntl.flock(l,fcntl.LOCK_EX)
        s=time.perf_counter()
        r=subprocess.run(["./study",str(i),str(i+1)],text=True,capture_output=True,check=True,timeout=5.0)
        assert time.perf_counter()-s<8
    assert len(r.stdout.splitlines())==5
    print(r.stdout,end="",flush=True)
