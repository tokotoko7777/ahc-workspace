"""Paired exact phase row scans on previously used dev2 0016..0023 only."""
from pathlib import Path
import csv,fcntl,hashlib,json,os,re,resource,statistics,subprocess,sys,time
from replay import replay
D=Path('run/dev2');W=Path('run/v13-phase-stock-same-work-old8')
P=Path('stage/ahc023-v13-phase-stock-scan-protocol/SHA256SUMS')
V=Path('run/native/exact-target/release/vis').resolve();L=Path('../ahc-research-recovery-20261217/benchmark.lock')
H=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def save(p,o):
    q=p.with_suffix(p.suffix+'.tmp')
    with q.open('x') as h:
        json.dump(o,h,indent=2,sort_keys=True);h.write('\n');h.flush();os.fsync(h.fileno())
    os.replace(q,p)
assert os.sched_getaffinity(0)=={8}
a,b=map(int,sys.argv[1:]);assert 16<=a<b<=24 and b-a<=2
I=json.loads((D/'manifest.json').read_text())[16:24]
assert [x['file'] for x in I]==[f'{x:04d}' for x in range(16,24)]
N=['orig32','compact16','simd16']
B=[Path('run/v13-phase-stock-'+q) for q in N]
same="initial season_area steps trials accepted best_updates dp_tried dp_kept dp_gain connected_start connected_best connected_steps connected_kept connected_up bfs_visits dp_calls dp_wins ring_swaps cut_cache_nodes".split()
W.mkdir(exist_ok=True)
pins=dict(work=[10000,120000],roles=dict(zip(N,map(H,B))),official=H(V),protocol=H(P),
    cohort=[{k:i[k] for k in ('file','d','input_sha')} for i in I],only_already_used=True,formal=False)
if (W/'PINS.json').exists():assert json.loads((W/'PINS.json').read_text())==pins
else:save(W/'PINS.json',pins)
for i,x in enumerate(I,16):
    f=x['file'];q=W/f;p=(D/(f+'.txt')).resolve()
    if (q/'CASE.json').exists():
        for r in json.loads((q/'CASE.json').read_text()):
            after=q/(f"{r['rep']}-{r['name']}")
            assert json.loads((after/'RESULT.json').read_text())==r and H(after/'out.txt')==r['out_sha']
        continue
    if q.exists():raise RuntimeError(f"unresolved case {f}; no repeated arms")
    if not a<=int(f)<b:continue
    assert H(p)==x['input_sha'];raw=p.read_bytes();rr=[];earliest=None
    with L.open('rb') as lock:
        st=os.fstat(lock.fileno());assert (st.st_dev,st.st_ino)==(65040,1222241)
        fcntl.flock(lock,fcntl.LOCK_EX);q.mkdir()
        try:
            for rep in range(2):
                block={}
                for k in range(3):
                    role=(i+rep+k)%3;h=q/f'{rep}-{N[role]}';h.mkdir()
                    save(h/'STARTED.json',dict(file=f,rep=rep,name=N[role],work=pins['work']))
                    before=resource.getrusage(resource.RUSAGE_CHILDREN);start=time.perf_counter_ns()
                    x0=subprocess.run([B[role],'0','-10000','-120000'],input=raw,capture_output=True,timeout=10)
                    wall=(time.perf_counter_ns()-start)/1e6;after=resource.getrusage(resource.RUSAGE_CHILDREN)
                    cpu=1000*(after.ru_utime+after.ru_stime-before.ru_utime-before.ru_stime)
                    (h/'out.txt').write_bytes(x0.stdout);(h/'stderr.txt').write_bytes(x0.stderr);x0.check_returncode()
                    sc,area,*_=replay(raw,x0.stdout)
                    stat={k.decode():int(z) for k,z in re.findall(rb'([a-z_]+)=(\d+)',x0.stderr)}
                    assert stat['steps']==10000 and stat['connected_steps']==120000 and stat['connected_best']==area
                    signed=(H(h/'out.txt'),[stat[k] for k in same])
                    assert earliest is None or earliest==signed;earliest=signed
                    native=subprocess.run([V,p,(h/'out.txt').resolve()],cwd=h,capture_output=True,check=True,timeout=8)
                    assert native.stdout==f'Score = {sc}\n'.encode()
                    r=dict(case=f,d=x['d'],role=role,name=N[role],rep=rep,cpu_ms=round(cpu,4),wall_ms=round(wall,4),
                           connected_us=stat['connected_profile_us'],score=sc,input_sha=x['input_sha'],out_sha=signed[0],**{k:stat[k] for k in same})
                    save(h/'RESULT.json',r);block[role]=r
                rr.extend(block[k] for k in range(3))
        finally:fcntl.flock(lock,fcntl.LOCK_UN)
        save(q/'CASE.json',rr)
        print(f,x['d'],[(r['name'],r['rep'],r['cpu_ms'],r['connected_us']) for r in rr],flush=True);time.sleep(.06)
if not all((W/x['file']/'CASE.json').exists() for x in I):sys.exit(0)
R=[r for x in I for r in json.loads((W/x['file']/'CASE.json').read_text())]
assert len(R)==48
with Path('pub/v13-phase-stock-same-work-old8.csv').open('x',newline='') as h:
    w=csv.DictWriter(h,list(R[0]),lineterminator='\n');w.writeheader();w.writerows(R)
o={}
for role in (1,2):
    for earlier in range(role):
        sliced=[(R[i+role],R[i+earlier]) for i in range(0,len(R),3)]
        sums=lambda k,j:sum(x[j][k] for x in sliced)
        ratios=lambda k:[x[0][k]/x[1][k] for x in sliced]
        o[N[role]+'-versus-'+N[earlier]]={k:dict(ratio=sums(k,0)/sums(k,1),median=statistics.median(ratios(k)),
              pairs_faster=sum(x<1 for x in ratios(k)),col=[round(x,5) for x in ratios(k)]) for k in ('cpu_ms','wall_ms','connected_us')}
o.update(native_independent_rows=48,same_work_bytes_and_trace_exact=True,protected_inputs_accessed=False)
save(W/'SUMMARY.json',o);print(json.dumps(o,indent=2))
