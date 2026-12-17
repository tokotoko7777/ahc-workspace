#!/usr/bin/env python3
"""One pinned Morton verification pass. Formal batch is a separate, explicitly armed phase."""
import argparse,csv,json,multiprocessing as mp,os,re,resource,subprocess,sys,time,traceback
from pathlib import Path
import q16_morton_formal_assets as s

S=(1<<63)-1
GRID=('grid_init','grid_count','grid_prefix','grid_scatter','grid_merge','grid_tile','grid_tile_points',
      'grid_occupied','grid_max_leaf','grid_box','grid_visit','grid_leaves','grid_tile_test','grid_tile_pruned',
      'grid_point','grid_equal_pruned','grid_coincident')
def cpu():
    u=resource.getrusage(resource.RUSAGE_CHILDREN)
    return u.ru_utime+u.ru_stime
def tr(eb,tag,optional=False):
    x=[v.split()[1:] for v in eb.decode().splitlines() if v.startswith(tag+' ')]
    if not x and optional:return None
    assert len(x)==1,(tag,len(x))
    r=dict(zip(x[0][::2],x[0][1::2],strict=True));assert len(r)*2==len(x[0])
    return r
def n(z,key):return int(z[key])
def trace_all(case,eb,score,replay):
    t=tr(eb,'TRACE048')
    assert t['fixed']=='0'
    b=tr(eb,'K4DUAL');assert b['arm']=='3' and bool(n(b,'applicable'))==s.k4(case)
    d=tr(eb,'K5PILOT',True);e=tr(eb,'K6PILOT',True)
    assert bool(d)==s.k5(case) and bool(e)==s.k6(case)
    qr=tr(eb,'Q16MEDIUM',True);assert bool(qr)==s.active(case)
    assert sum(bool(x) for x in (s.k4(case),d,e,qr))<=1
    q=tr(eb,'RUN048')
    original=n(q,'actual')
    assert original==n(b,'old')
    a,c=n(b,'q19'),n(b,'q38')
    v=min(a,c);expected=0 if v>=original else 19 if a<=c else 38
    assert n(b,'chosen')==expected
    if not s.k4(case):
        assert a==c==S and n(b,'q19_done')==n(b,'q38_done')==n(b,'build_us')==0
    if expected:original=v
    if d:
        assert d['arm']=='3' and n(d,'old')==original
        a,c=n(d,'q19'),n(d,'q38')
        v=min(a,c);expected=0 if v>=original else 19 if a<=c else 38
        assert n(d,'chosen')==expected and n(d,'actual')==min(v,original)
        for b0,sc in ((19,a),(38,c)):
            if sc<S:
                assert n(d,f'n{b0}')==1000 and 1000<=n(d,f'pours{b0}')<=1004
                assert 0<n(d,f'ops{b0}')<=min(int(case['T']),14005)
        original=n(d,'actual')
    if e:
        assert e['arm']=='2' and n(e,'old')==original
        ready=n(e,'ready');v=n(e,'score')
        assert ready in (0,1) and 0<=n(e,'done')<=1000
        if ready:
            assert v<S and n(e,'done')==1000 and e['stop']=='complete'
            assert 1000<=n(e,'pours')<=1005 and 0<n(e,'ops')<=min(int(case['T']),16006)
        else:assert v==S
        expected=30 if ready and v<original else 0
        assert n(e,'chosen')==expected and n(e,'actual')==(v if expected else original)
        if expected:assert (n(e,'pours'),n(e,'ops'))==replay[1:3]
        original=n(e,'actual')
    final=original
    if qr:
        assert qr['arm']=='2' and n(qr,'old')==original
        assert all(n(qr,k)>=0 for k in GRID)
        ready=n(qr,'ready');v=n(qr,'score');k=int(case['K'])
        mesh=k+15*k*(k-1)//2+105*k*(k-1)*(k-2)//6
        assert ready in (0,1) and 0<=n(qr,'done')<=1000
        assert n(qr,'grid_count')<=mesh and n(qr,'grid_scatter')<=mesh
        assert n(qr,'grid_prefix')<=32768 and n(qr,'grid_occupied')<=32768
        if ready:
            assert qr['stop']=='complete' and n(qr,'done')==1000
            assert n(qr,'mesh')==n(qr,'grid_count')==n(qr,'grid_scatter')==mesh
            assert n(qr,'unique')==0 and n(qr,'grid_prefix')==32768 and n(qr,'grid_point')>=1000*k
            assert 0<=n(qr,'P')==n(qr,'B')<=min(23,k+3)
            assert 1000<=n(qr,'V')<=1019 and 0<n(qr,'O')<=min(int(case['T']),10038)
            assert n(qr,'left')==16*(n(qr,'V')-1000)
            assert qr['score']==qr['lower']==qr['upper']
        else:assert v==S
        select=bool(ready and v<original)
        assert n(qr,'chosen')==select and n(qr,'actual')==(v if select else original)
        if select:
            assert (n(qr,'V'),n(qr,'O'))==replay[1:3]
            assert replay[6]==0 and abs(replay[7])<1e-7 and abs(replay[8]-n(qr,'left')/16)<1e-6
        final=n(qr,'actual')
    assert score==final
    return dict(trace=t,old_actual_before_q16=original,k4=b,k5=d,k6=e,q16=qr)

def one(p,case,dir_,bfs,bits,solo):
    name=case['file'];worker=case['worker']
    assert os.sched_getaffinity(0)=={int(worker)}
    inp=Path(case['input_path']);raw=inp.read_bytes()
    assert s.h(raw)==case['input_sha'] and tuple(map(int,raw.splitlines()[0].split()))==(
        20,int(case['K']),1000,int(case['T']),int(case['D']))
    mode=case['mode']
    flags=s.D_FLAGS if mode=='explicit' else ()
    if not solo:assert mode=='explicit'
    cmd=(p['D_binary'],*flags)
    start=time.monotonic_ns();cpu0=cpu()
    try:
        r=subprocess.run([str(x) for x in cmd],input=raw,capture_output=True,timeout=3.15,check=False)
        status='ok' if r.returncode==0 else 'exit'
    except subprocess.TimeoutExpired as e:
        r=e;status='timeout'
    wall=time.monotonic_ns()-start;cp=cpu()-cpu0
    ob,eb=r.stdout or b'',r.stderr or b''
    out=dir_/(name+'.out');out.write_bytes(ob);(dir_/(name+'.err')).write_bytes(eb)
    jo=je=b''
    err=[];o={}
    if status=='ok':
        try:
            v=subprocess.run([p['judge'],inp,out],cwd=dir_,capture_output=True,timeout=18,check=False)
            jo,je=v.stdout,v.stderr
            rx=re.fullmatch(rb'Score = ([0-9]+)\s*',jo)
            assert v.returncode==0 and rx and int(rx[1])>0
            cost=int(rx[1]);a=bfs(raw,ob);b=bits(raw,ob)
            assert a[:3]==b[:3] and a[0]==cost
            assert 1000<=a[1] and 1000+a[1]<=a[2]<=int(case['T'])
            trc=trace_all(case,eb,cost,b)
            o=dict(official=cost,independent_bits=b[0],independent_bfs=a[0],pours=a[1],ops=a[2],raw_error=a[-1],
                   material=int(case['D'])*(a[1]-1000),**trc)
            o['error_points']=cost-1-o['material'];assert o['error_points']>=0
        except Exception as e:
            err.append(repr(e));status='verification-failed'
        if status=='ok' and wall>=3000000000:status='wall-over-3'
        if status=='ok' and solo and wall>2600000000:status='solo-wall-guard'
    (dir_/(name+'.judge')).write_bytes(jo)
    if je:(dir_/(name+'.judge-err')).write_bytes(je)
    (dir_/'vis.html').unlink(missing_ok=True)
    z=dict(**{k:case[k] for k in s.COMMON},worker=int(worker),mode=mode,
           flags=list(flags),status=status,wall_ns=wall,cpu_s=cp,out_sha=s.h(ob),err_sha=s.h(eb),
           judge_sha=s.h(jo),errors=err,formal_cost=o['official'] if status=='ok' else 0,**o)
    if solo:z.update(label=case['label'],scope=case['scope'])
    return z

def worker(core,rows,p,root,solo):
    os.sched_setaffinity(0,{core});assert os.sched_getaffinity(0)=={core}
    w=root/f'worker-{core}';w.mkdir()
    sys.path.insert(0,str(p['bfs'].parent))
    from replay import replay
    from replay_bits import replay_bits
    with (w/'rows.jsonl').open('x') as f:
        for i,r in enumerate(rows,1):
            q=one(p,r,w,replay,replay_bits,solo)
            f.write(json.dumps(q,separators=(',',':'))+'\n');f.flush()
            if solo or i%25==0 or i==len(rows) or q['status']!='ok':
                print(core,i,'/',len(rows),r['file'],q['status'],flush=True)
    s.mj(w/'resource.json',dict(core=core,peak_kib_incl_child=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss))

def jsonl(path):return [json.loads(line) for line in path.read_text().splitlines()]

def phase_solo(a,p):
    pin=a.prepared/'solo10.csv';receipt=s.j(a.prepared/'asset-seal.json')
    assert s.sha(pin)==receipt['solo_plan_sha']==a.solo_plan_sha
    rows=s.csvr(pin)
    assert rows==[{k:str(v) for k,v in r.items()} for r in s.solo_plan(a,p)]
    assert os.sched_getaffinity(0)=={6} and len(rows)==10
    a.out.mkdir(exist_ok=False)
    log=dict(n=10,D_binary=s.PINS['D_binary'],D_source=s.PINS['D_source'],
        mode='nonauthentic-solo',core=6,plan_sha=a.solo_plan_sha,start_ns=time.time_ns(),genuine_opened=False)
    s.mj(a.out/'run.json',log)
    worker(6,rows,p,a.out,True);f=a.out/'worker-6/rows.jsonl'
    x=jsonl(f);assert len(x)==10
    ok=[r for r in x if r['status']=='ok']
    explicit=[r for r in ok if r['mode']=='explicit' and r['scope']=='q16']
    old4=[r for r in ok if r['scope']=='old-k4'];old5=[r for r in ok if r['scope']=='old-k5']
    old6=[r for r in ok if r['scope']=='old-k6']
    old_complete=(
        len(old4)==len(old5)==len(old6)==1 and
        old4[0]['k4']['q19_done']==old4[0]['k4']['q38_done']=='1000' and
        old5[0]['k5']['n19']==old5[0]['k5']['n38']=='1000' and
        old6[0]['k6']['done']=='1000' and old6[0]['k6']['ready']=='1')
    complete=sum(r['q16']['ready']=='1' for r in explicit)
    d=[r for r in ok if r['mode']=='default'];base=[r for r in explicit if r['label']==s.DEFAULT_LABEL]
    default=False
    if len(d)==len(base)==1 and d[0]['q16']['ready']==base[0]['q16']['ready']=='1':
        u,v=d[0],base[0]
        keys=('score','P','O','V','recipe','output','charge','polls',*GRID)
        default=(not u['flags'] and all(u['q16'][k]==v['q16'][k] for k in keys))
    ds=dict(evaluated=bool(d and base))
    if d and base:
        ds.update(default_sha=d[0]['out_sha'],explicit_sha=base[0]['out_sha'],
                  identical_output_descriptive=d[0]['out_sha']==base[0]['out_sha'],
                  default_q16_selected=(d[0]['q16'] or {}).get('chosen'),
                  explicit_q16_selected=(base[0]['q16'] or {}).get('chosen'))
    maxwall=max(z['wall_ns'] for z in x)
    proof=dict(n=10,valid=len(ok),complete_active_explicit=complete,old_on_complete=old_complete,
              default_hash_agrees=default,default_label=s.DEFAULT_LABEL,default_output_descriptive=ds,max_wall_ns=maxwall,
              explicit_flags=list(s.D_FLAGS),default_flags=[],rows_sha=s.sha(f),
              solo_plan_sha=a.solo_plan_sha,genuine_opened=False,D_binary=s.PINS['D_binary'],
              pass_solo=len(ok)==10 and complete==4 and old_complete and default and maxwall<=2600000000)
    s.mj(a.out/'solo-proof.json',proof)
    print(json.dumps(proof),flush=True)
    assert proof['pass_solo'],'no formal after a failed standalone/default check'

def phase_formal(a,p):
    ready=s.verify_solo(a.solo_proof,a.solo_sha)
    lock=a.prepared/'formal-lock.json';base=a.prepared/'formal.csv'
    assert s.sha(lock)==a.formal_lock_sha and s.sha(base)==a.formal_csv_sha
    x=s.j(lock)
    assert x['phase']=='formal-preflight' and x['pinned_sha']==s.PINS and x['verified_sha']==s.PINS
    assert x['formal_csv_sha']==a.formal_csv_sha and x['solo_sha']==a.solo_sha and x['input_digest_ordered']==s.ORDERED
    rows=s.csvr(base);assert len(rows)==s.N and set(range(7))<=os.sched_getaffinity(0)
    assert [r['file'] for r in rows]==[f'{i:04d}' for i in range(s.N)]
    assert all(i%7==int(r['worker'])==int(r['A_worker']) for i,r in enumerate(rows))
    assert x['morton_scope']==sum(s.active(r) for r in rows)
    a.out.mkdir(exist_ok=False)
    meta=dict(n=s.N,cores=list(range(7)),flags=list(s.D_FLAGS),source_sha=s.PINS['D_source'],
        binary_sha=s.PINS['D_binary'],formal_csv_sha=a.formal_csv_sha,formal_lock_sha=a.formal_lock_sha,
        solo_sha=a.solo_sha,solo_pass=ready['pass_solo'],start_ns=time.time_ns(),A_not_rerun=True)
    s.mj(a.out/'run-start.json',meta)
    p0=[]
    for i in range(7):
        q=mp.Process(target=worker,args=(i,rows[i::7],p,a.out,False));q.start();p0.append(q)
    for q in p0:q.join()
    meta.update(finish_ns=time.time_ns(),worker_exit=[q.exitcode for q in p0])
    s.mj(a.out/'run.json',meta)
    assert meta['worker_exit']==[0]*7,'preserve partial run, no retries or replacement'

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('phase',choices=('solo','formal'));s.common_args(ap)
    ap.add_argument('--prepared',type=Path,required=True)
    ap.add_argument('--solo-plan-sha');ap.add_argument('--solo-proof',type=Path);ap.add_argument('--solo-sha')
    ap.add_argument('--formal-lock-sha');ap.add_argument('--formal-csv-sha')
    ap.add_argument('--solo-go',action='store_true');ap.add_argument('--formal-go',action='store_true')
    a=ap.parse_args();s.resolve(a);s.auth()
    assert all(getattr(a,k) for k in ('formal','morton','gate','history','out'))
    p,_=s.seal(a)
    if a.phase=='solo':
        assert a.solo_go and not a.formal_go and a.solo_plan_sha
        phase_solo(a,p)
    else:
        assert a.formal_go and not a.solo_go and all(getattr(a,k) for k in (
            'solo_proof','solo_sha','formal_lock_sha','formal_csv_sha'))
        phase_formal(a,p)
if __name__=='__main__':main()
