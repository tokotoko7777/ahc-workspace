"""Actual 1700 ms, two alternating rounds on already used dev3 0000–0007."""
from pathlib import Path
import csv,fcntl,hashlib,json,os,re,statistics,subprocess,sys,time
from collections import defaultdict
from replay import replay
from v3_prospective_harness import run_solver
D=Path('run/dev3');W=Path('run/v13-phase-stock-equal-old8')
P=Path('stage/ahc023-v13-phase-stock-scan-protocol/SHA256SUMS')
S=Path('src/v13_candidate_phase_stock_scan.cpp')
B=[Path('run/candidate-composed-v3'),Path('run/v13-candidate-phase-stock-scan')]
V=Path('run/native/exact-target/release/vis').resolve();L=Path('../ahc-research-recovery-20261217/benchmark.lock')
H=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def dump(p,data):
    q=p.with_suffix(p.suffix+'.tmp')
    with q.open('x') as h:
        json.dump(data,h,indent=2,sort_keys=True);h.write('\n');h.flush();os.fsync(h.fileno())
    os.replace(q,p)
assert os.sched_getaffinity(0)=={8}
assert H(B[0])=='ee48cc74d9fecb6655be88faf01b60a4b7c88f4a0079a476a1fb305e00b975c4'
assert H(S)=='da8d190cfe2a6a972853a3892e1cdd4821951c1fdbc50cc1a712fb16e2a872af'
assert H(P)=='8885edb2dd59ddafe7023058263b846b033e16f955ee4cee630243d5642db3a7'
lo,hi=map(int,sys.argv[1:]);assert 0<=lo<hi<=8 and hi-lo<=1
I=json.loads((D/'manifest.json').read_text())[:8]
assert [x['file'] for x in I]==[f'{i:04d}' for i in range(8)]
pins=dict(cases=[{k:x[k] for k in ('file','d','input_sha')} for x in I],scope='separate previously used dev3 only; archived dev2 was the fixed-work calibration',
   baseline=H(B[0]),v13=H(B[1]),candidate_source=H(S),repeats=2,nominal_ms=1700,native=H(V),protocol=H(P),
   assessment='A fair same time test, no rank/adoption: +0.30% score across all pairs, >=60% wins, no d aggregate negative, without biggest win remains positive; record both warm and connected work')
W.mkdir(exist_ok=True)
if (W/'PINS.json').exists():assert json.loads((W/'PINS.json').read_text())==pins
else:dump(W/'PINS.json',pins)
stats="initial season_area steps accepted connected_start connected_best connected_steps connected_kept connected_up bfs_visits witness_trials witness_kept".split()
for j,x in enumerate(I):
    f=x['file'];folder=W/f;p=(D/(f+'.txt')).resolve()
    if (folder/'CASE.json').exists():
        for row in json.loads((folder/'CASE.json').read_text()):
            q=folder/f"{row['rep']}-{row['role']}"
            assert json.loads((q/'RESULT.json').read_text())==row and H(q/'out.txt')==row['out_sha256']
        continue
    if folder.exists():raise RuntimeError(f"unfinished {f}; retain without rerun")
    if not lo<=j<hi:continue
    assert H(p)==x['input_sha'];raw=p.read_bytes()
    rr=[]
    with L.open('rb') as h:
        st=os.fstat(h.fileno());assert (st.st_dev,st.st_ino)==(65040,1222241)
        fcntl.flock(h,fcntl.LOCK_EX);folder.mkdir()
        try:
            for rep in range(2):
                block={}
                for role in ((j+rep)%2,1-(j+rep)%2):
                    q=folder/f'{rep}-{role}';q.mkdir()
                    dump(q/'STARTED.json',dict(file=f,role=role,rep=rep,nominal_ms=1700))
                    timer=run_solver([str(B[role])],p,q)
                    dump(q/'CLOCK.json',timer)
                    assert timer['rc']==0 and not timer['timed_kill'] and timer['wall_ms']<1900 and timer['rss_kib']<1048576
                    sc,area,*_=replay(raw,(q/'out.txt').read_bytes());assert sc==area*25
                    native=subprocess.run([V,p,(q/'out.txt').resolve()],cwd=q,capture_output=True,check=True,timeout=8)
                    assert native.stdout==f'Score = {sc}\n'.encode() and not native.stderr
                    d={k.decode():int(v) for k,v in re.findall(rb'([a-z_]+)=(\d+)',(q/'stderr.txt').read_bytes())}
                    assert all(k in d for k in stats)
                    r=dict(file=f,d=x['d'],rep=rep,role=role,score=sc,input_sha=x['input_sha'],**timer,**{k:d[k] for k in stats})
                    dump(q/'RESULT.json',r);block[role]=r
                rr.extend(block[k] for k in range(2))
        finally:fcntl.flock(h,fcntl.LOCK_UN)
    dump(folder/'CASE.json',rr)
    print(f,x['d'],'legal x4',*[r['wall_ms'] for r in rr],flush=True)
    time.sleep(.07)
if not all((W/x['file']/'CASE.json').exists() for x in I):sys.exit(0)
R=[r for x in I for r in json.loads((W/x['file']/'CASE.json').read_text())]
assert len(R)==32
with Path('pub/v13-phase-stock-equal-old8.csv').open('x',newline='') as h:
    w=csv.DictWriter(h,list(R[0]),lineterminator='\n');w.writeheader();w.writerows(R)
Delta=[];rdec=defaultdict(int);perd=defaultdict(int);old=new=0
for i in range(0,len(R),2):
    a,b=R[i:i+2];assert a['role']==0 and b['role']==1
    v=b['score']-a['score'];Delta.append(v);rdec[a['file']]+=v;perd[a['d']]+=v;old+=a['score'];new+=b['score']
o=dict(base=old,live=new,gain=new-old,percent=100*(new-old)/old,
  paired_wtl=[sum(v>0 for v in Delta),sum(v==0 for v in Delta),sum(v<0 for v in Delta)],
  minimum=min(Delta),individual_deltas=Delta,per_case=rdec,per_d=perd,
  without_biggest_case=new-old-max(rdec.values()),both_official_independent_agreed=32)
for name,i in [('base_work',0),('candidate_work',1)]:
    group=[r for r in R if r['role']==i]
    o[name]={k:sum(r[k] for r in group) for k in ['steps','connected_steps','connected_best','connected_start','season_area','cpu_ms','witness_trials','bfs_visits']}
    o[name]['max_wall_ms']=max(r['wall_ms'] for r in group)
    o[name]['median_wall_ms']=statistics.median(r['wall_ms'] for r in group)
o['connected_proposals_ratio']=o['candidate_work']['connected_steps']/o['base_work']['connected_steps']
dump(W/'SUMMARY.json',o);print(json.dumps(o,indent=2))
