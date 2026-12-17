#!/usr/bin/env python3
"""Prepared AHC048 K5 portfolio formal worker. Do not execute without a separate approved plan."""
import argparse,csv,hashlib,json,multiprocessing as mp,os,re,resource,subprocess,time
from pathlib import Path
from replay import replay
from replay_bits import replay_bits
SOURCE='3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589'
BINARY='deb17cb4dd902e1ba7965cdc24775c2c6796af1b972dc9baf1acc8064b362767'
VIS='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
MODE=('k5-portfolio','0')
MISSING=(1<<63)-1
TIMELIMIT=3.0
SOLO_MAX=2.60
COLS=('file seed input_sha K T D worker status wall cpu out_sha err_sha judge_sha cost official independent_bits independent_bfs '
      'pours ops error guard_k5 k5_trace k5_chosen k5_old k5_q19 k5_q38 k5_done19 k5_done38 k5_hash19 k5_hash38 '
      'k5_ops19 k5_ops38 k5_pours19 k5_pours38 k5_us19 k5_us38 k5_build_us k4_app k4_chosen k4_q19 k4_q38 '
      'k4_build_us k4_old old_done old_called old_plan_hash old_policies_hash').split()
def sha(x): return hashlib.sha256(x).hexdigest()
def cpu():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime
def tab(p):return list(csv.DictReader(p.open()))
def trace(x,tag):
    t,=[y.split()[1:] for y in x.decode().splitlines() if y.startswith(tag+' ')]
    return {k:(v if k=='stop' else int(v)) for k,v in zip(t[::2],t[1::2],strict=True)}
def single(g,folder,core,solver,vis):
    f=g['file'];inp=Path(g['input_path']).resolve();raw=inp.read_bytes()
    n,k,h,T,D=map(int,raw.splitlines()[0].split())
    assert (n,k,h,T,D)==(20,int(g['K']),1000,int(g['T']),int(g['D']))
    assert sha(raw)==g['input_sha']
    r={c:0 for c in COLS}
    r.update({c:g[c] for c in ('file','seed','input_sha','K','T','D')})
    r.update(worker=core,status='ok',guard_k5=int(k==5 and T>=14005))
    st=time.monotonic_ns();cs=cpu()
    try:
        x=subprocess.run([solver,*MODE],input=raw,capture_output=True,timeout=3.15)
        out,err=x.stdout,x.stderr
        if x.returncode:r['status']='exit'
    except subprocess.TimeoutExpired as e:
        r['status']='timeout';out,err=e.stdout or b'',e.stderr or b''
    w=(time.monotonic_ns()-st)/1e9
    r.update(wall=f'{w:.9f}',cpu=f'{cpu()-cs:.9f}',out_sha=sha(out),err_sha=sha(err))
    o=folder/(f+'.out');o.write_bytes(out);(folder/(f+'.err')).write_bytes(err)
    errors=[];judge=b''
    if r['status']=='ok':
        try:
            v=subprocess.run([vis,inp,o],cwd=folder,capture_output=True,timeout=18)
            judge=v.stdout
            if v.stderr:(folder/(f+'.judge-err')).write_bytes(v.stderr)
            assert v.returncode==0
            r['official']=int(re.fullmatch(rb'Score = (\d+)\s*',judge)[1])
        except Exception as e:errors.append(('official',repr(e)))
        variants={}
        for key,func in (('independent_bits',replay_bits),('independent_bfs',replay)):
            try:
                z=func(raw,out);r[key]=z[0];variants[key]=z
            except Exception as e:errors.append((key,repr(e)))
        try:
            a=trace(err,'K4DUAL'); t=trace(err,'TRACE048')
            assert t['fixed']==0 and a['arm']==3
            k4=int(k==4 and T>=12004)
            assert a['applicable']==k4
            if not k4:assert a['chosen']==a['q19_done']==a['q38_done']==a['build_us']==0 and a['q19']==a['q38']==MISSING
            tags=[t for t in err.splitlines() if t.startswith(b'K5PILOT ')]
            assert len(tags)==r['guard_k5']
            r.update(k4_app=k4,k4_chosen=a['chosen'],k4_old=a['old'],k4_q19=a['q19'],k4_q38=a['q38'],k4_build_us=a['build_us'],
                     old_done=t['completed'],old_called=t['called'],old_plan_hash=t['integer_hash'],old_policies_hash=t['candidate_hash'])
            old=min(a['old'],a['q19'],a['q38'])
            if r['guard_k5']:
                b=trace(err,'K5PILOT')
                assert b['arm']==3 and b['old']==a['old'] and k4==0
                r.update(k5_trace=1,k5_chosen=b['chosen'],k5_old=b['old'],k5_q19=b['q19'],k5_q38=b['q38'],
                         k5_done19=b['n19'],k5_done38=b['n38'],k5_hash19=b['w19'],k5_hash38=b['w38'],
                         k5_ops19=b['ops19'],k5_ops38=b['ops38'],k5_pours19=b['pours19'],k5_pours38=b['pours38'],
                         k5_us19=b['us19'],k5_us38=b['us38'],k5_build_us=b['build_us'])
                pred=min(old,b['q19'],b['q38'])
                mode=0 if pred==old else 19 if pred==b['q19'] else 38
                assert pred==b['actual']==r['official'] and mode==b['chosen']
                for q in (19,38):
                    if b[f'q{q}']<MISSING:
                        assert b[f'n{q}']==1000 and b[f'ops{q}']<=14005 and 1000<=b[f'pours{q}']<=1004
                if not errors and mode:
                    u=variants['independent_bits']
                    assert u[1]==b[f'pours{mode}'] and u[2]==b[f'ops{mode}'] and u[6]==0 and abs(u[7])<1e-7
            else:assert old==r['official']
            if not errors:
                a0,b0=variants['independent_bits'],variants['independent_bfs']
                assert a0[:3]==b0[:3] and a0[0]==r['official']>0 and a0[2]<=T and a0[1]>=1000
                r.update(cost=a0[0],pours=a0[1],ops=a0[2],error=f'{a0[-1]:.16g}')
        except Exception as e:errors.append(('trace_or_score',repr(e)))
        if errors:r['status']='validation-failed'
        elif w>=TIMELIMIT:r['status']='wall-over-3'
    r['judge_sha']=sha(judge);(folder/(f+'.judge')).write_bytes(judge)
    if errors:(folder/(f+'.check-error')).write_text(json.dumps(errors)+'\n')
    return r
def job(core,root,solver,vis,s):
    os.sched_setaffinity(0,{core});assert os.sched_getaffinity(0)=={core}
    d=root/f'worker-{core}';d.mkdir()
    with (d/'results.csv').open('w') as ledger:
        t=csv.DictWriter(ledger,COLS);t.writeheader()
        for j,x in enumerate(s,1):
            r=single(x,d,core,solver,vis);t.writerow(r);ledger.flush()
            if j%25==0 or j==len(s) or r['status']!='ok':
                print(core,j,'/',len(s),r['file'],r['status'],flush=True)
def run():
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=('solo','batch'));p.add_argument('inputs',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--approved-only',action='store_true')
    z=p.parse_args()
    assert z.approved_only,'Formal execution requires separate parent authorization'
    source=Path('run/k5_live_pilot.cpp');solver=Path('bin/k5_live_pilot').resolve();vis=Path('official/tools/target/release/vis').resolve()
    assert sha(source.read_bytes())==SOURCE and sha(solver.read_bytes())==BINARY and sha(vis.read_bytes())==VIS
    rows=tab(z.inputs)
    n=9 if z.mode=='solo' else 2000
    assert len(rows)==len({r['input_sha'] for r in rows})==n
    if z.mode=='batch':
        assert [r['file'] for r in rows]==[f'{i:04}' for i in range(n)]
        assert sum(int(r['K'])==5 and int(r['T'])>=14005 for r in rows)==56
    cores=[6] if z.mode=='solo' else list(range(7))
    assert set(cores)<=os.sched_getaffinity(0)
    info=dict(started_ns=time.time_ns(),mode=z.mode,cores=cores,n=n,cli=MODE,source_sha=SOURCE,binary_sha=BINARY,vis_sha=VIS,
              input_csv_sha=sha(z.inputs.read_bytes()),single_solver_wall=z.mode=='solo')
    d=z.output.resolve();d.mkdir(exist_ok=False)
    (d/'run.json').write_text(json.dumps(info,indent=2)+'\n')
    if z.mode=='solo':
        job(6,d,solver,vis,rows)
        a=tab(d/'worker-6'/'results.csv')
        valid=sum(x['status']=='ok' for x in a)
        wall=max(float(x['wall']) for x in a)
        stage5=[x for x in a if int(x['guard_k5'])]
        assert len(a)==n and len(stage5)==5
        whole=all(int(x['k5_done19'])==int(x['k5_done38'])==1000 and int(x['k5_q19'])<MISSING and int(x['k5_q38'])<MISSING for x in stage5)
        s=dict(n=n,valid=valid,maxwall=wall,maxcpu=max(float(x['cpu']) for x in a),maxrss_child_kib=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,
               all_eligible_complete=whole,pass_solo=valid==n and wall<=SOLO_MAX and whole)
        (d/'solo.json').write_text(json.dumps(s,indent=2)+'\n')
        print(json.dumps(s),flush=True)
        assert s['pass_solo']
    else:
        w=[]
        for i,c in enumerate(cores):
            p=mp.Process(target=job,args=(c,d,solver,vis,rows[i::len(cores)]));p.start();w.append(p)
        for p in w:p.join()
        info['worker_rc']=[p.exitcode for p in w]
        assert all(rc==0 for rc in info['worker_rc'])
    info['ended_ns']=time.time_ns();(d/'run.json').write_text(json.dumps(info,indent=2)+'\n')
if __name__=='__main__':run()
