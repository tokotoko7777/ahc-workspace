#!/usr/bin/env python3
"""One frozen dual-portfolio invocation per case. No archives are read in solo mode."""
import argparse,csv,hashlib,json,multiprocessing as mp,os,re,resource,subprocess,time
from pathlib import Path
from replay_bits import replay_bits
from replay import replay
SOURCE='e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6'
BINARY='f1f25b9f59813bc78071fe48b629aceb07a8697a348fa5619225602161173c6f'
VIS='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
MODE=('dual-portfolio','0')
MISSING=(1<<63)-1
FIELDS=('file seed input_sha K T D worker status wall cpu out_sha err_sha judge_sha '
        'cost official independent_bits independent_bfs pours ops error '
        'applicable chosen old q19 q38 q19_done q38_done build_us q19_us q38_us legacy_us draw_us old_moving final_q').split()
CORE_TL=3.0;SOLO_LIMIT=2.60
def sha(x):return hashlib.sha256(x).hexdigest()
def read(p):return list(csv.DictReader(p.open()))
def parse(t,tag):
    s,=[row.split()[1:] for row in t.splitlines() if row.startswith(tag+' ')]
    return dict(zip(s[::2],s[1::2],strict=True))
def cpu():
    a=resource.getrusage(resource.RUSAGE_CHILDREN)
    return a.ru_utime+a.ru_stime
def run_case(row,folder,core,solver,vis):
    key=row['file'];inp=Path(row['input_path']);raw=inp.read_bytes()
    assert sha(raw)==row['input_sha']
    n,k,h,T,D=map(int,raw.splitlines()[0].split())
    assert (n,h,k,T,D)==(20,1000,int(row['K']),int(row['T']),int(row['D']))
    rec={f:row[f] for f in ('file','seed','input_sha','K','T','D')}
    rec.update(worker=core,status='ok')
    rec.update({c:0 for c in FIELDS if c not in rec})
    t0=time.monotonic_ns();c0=cpu()
    try:
        z=subprocess.run([solver,*MODE],input=raw,capture_output=True,timeout=3.15)
        out,err=z.stdout,z.stderr
        if z.returncode:rec['status']='exit'
    except subprocess.TimeoutExpired as e:
        out,err=e.stdout or b'',e.stderr or b''
        rec['status']='timeout'
    wall=(time.monotonic_ns()-t0)/1e9
    rec.update(wall=f'{wall:.9f}',cpu=f'{cpu()-c0:.9f}',out_sha=sha(out),err_sha=sha(err))
    f=folder/(key+'.out');f.write_bytes(out);(folder/(key+'.err')).write_bytes(err)
    judge=b''
    errors=[]
    if rec['status']=='ok':
        try:
            j=subprocess.run([vis,inp,f],cwd=folder,capture_output=True,timeout=15)
            judge=j.stdout
            if j.stderr:(folder/(key+'.judge-err')).write_bytes(j.stderr)
            assert j.returncode==0
            rec['official']=int(re.fullmatch(rb'Score = (\d+)\s*',judge)[1])
        except (AssertionError,subprocess.SubprocessError,ValueError,TypeError) as e:
            errors.append(('official',repr(e)))
        answers={}
        for tag,fun in [('independent_bits',replay_bits),('independent_bfs',replay)]:
            try:
                r=fun(raw,out);rec[tag]=r[0];answers[tag]=r
            except (AssertionError,TypeError,ValueError,IndexError,KeyError) as e:
                errors.append((tag,repr(e)))
        try:
            v=err.decode()
            a=parse(v,'K4DUAL');b=parse(v,'RUN048');c=parse(v,'TRACE048')
            # All official cases are the timed S policy, and no arm substitution is allowed.
            assert int(a['arm'])==3 and int(c['fixed'])==0
            assert int(a['old'])==int(b['actual'])
            K=int(k==4 and T>=12004);assert int(a['applicable'])==K
            for x in ('applicable','chosen','old','q19','q38','q19_done','q38_done','build_us','q19_us','q38_us'):
                rec[x]=int(a[x])
            rec.update(legacy_us=int(re.search(r'\blegacy_us (\d+)',v)[1]),
                       draw_us=int(re.search(r'\bdraw_us (\d+)',v)[1]),
                       old_moving=int(re.search(r'\bselected (\d+)',v)[1]),
                       final_q=int(re.search(r'\bfinal_q (\d+)',v)[1]))
            assert min(rec['old'],rec['q19'],rec['q38'])==rec['official']
            assert rec['chosen']==(0 if rec['official']==rec['old'] else 38 if rec['q38']<rec['q19'] else 19)
            if not K:
                assert rec['chosen']==rec['build_us']==rec['q19_done']==rec['q38_done']==0
                assert rec['q19']==rec['q38']==MISSING
            if not errors:
                r=answers['independent_bits'];s=answers['independent_bfs']
                assert r[:3]==s[:3] and r[0]==rec['official']>0 and r[1]>=1000 and r[2]<=T
                if rec['chosen']:
                    assert r[1]==int(a['selected_pours']) and r[2]==int(a['selected_walls'])+h+r[1]
                    assert r[6]==0 and abs(r[7])<1e-7 and r[1]<=1003
                rec.update(cost=r[0],pours=r[1],ops=r[2],error=f'{r[-1]:.16g}')
        except (AssertionError,TypeError,UnicodeError,ValueError,IndexError,KeyError) as e:
            errors.append(('trace_or_agreement',repr(e)))
        if errors:rec['status']='validation-failed'
        elif wall>=CORE_TL:rec['status']='wall-over-3'
    rec['judge_sha']=sha(judge)
    (folder/(key+'.judge')).write_bytes(judge)
    if errors:(folder/(key+'.check-error')).write_text(json.dumps(errors)+'\n')
    return rec
def job(core,root,solver,vis,rows):
    os.sched_setaffinity(0,{core});assert os.sched_getaffinity(0)=={core}
    folder=root/f'worker-{core}';folder.mkdir()
    with (folder/'results.csv').open('w') as f:
        w=csv.DictWriter(f,FIELDS);w.writeheader();f.flush()
        for i,row in enumerate(rows,1):
            r=run_case(row,folder,core,solver,vis);w.writerow(r);f.flush()
            if r['status']!='ok':print(core,row['file'],r['status'],flush=True)
            if i%25==0 or i==len(rows):print('cpu',core,i,'/',len(rows),flush=True)
def main():
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=['solo','batch'])
    p.add_argument('ledger',type=Path)
    p.add_argument('output',type=Path)
    a=p.parse_args();solver=Path('bin/k4_dual').resolve();vis=Path('official/tools/target/release/vis').resolve()
    assert sha(solver.read_bytes())==BINARY and sha(vis.read_bytes())==VIS and sha(Path('run/k4_dual.cpp').read_bytes())==SOURCE
    rows=read(a.ledger);count=9 if a.mode=='solo' else 2000
    assert len(rows)==count and len({r['input_sha'] for r in rows})==count
    if a.mode=='batch':assert [r['file'] for r in rows]==[f'{i:04d}' for i in range(count)]
    cores=[6] if a.mode=='solo' else list(range(7))
    assert set(cores)<=os.sched_getaffinity(0)
    root=a.output.resolve();root.mkdir(parents=True)
    meta=dict(mode=a.mode,source_sha=SOURCE,binary_sha=BINARY,vis_sha=VIS,cli=MODE,
              cores=cores,n=count,started_ns=time.time_ns(),single_solver_wall=(a.mode=='solo'))
    (root/'run.json').write_text(json.dumps(meta,indent=2)+'\n')
    if a.mode=='solo':
        job(6,root,solver,vis,rows)
        got=read(root/'worker-6'/'results.csv')
        assert len(got)==count
        result=dict(n=count,valid=sum(p['status']=='ok' for p in got),max_wall=max(float(p['wall']) for p in got),
                    max_cpu=max(float(p['cpu']) for p in got),max_rss_child_kib=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss)
        result['pass']=result['valid']==count and result['max_wall']<=SOLO_LIMIT
        (root/'solo.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2),flush=True)
        assert result['pass'],'official batch forbidden when solo fails'
    else:
        worker=[]
        for i,c in enumerate(cores):
            b=mp.Process(target=job,args=(c,root,solver,vis,rows[i::len(cores)]));b.start();worker.append(b)
        for b in worker:b.join()
        meta['worker_rc']=[b.exitcode for b in worker]
        assert all(x==0 for x in meta['worker_rc'])
    meta['ended_ns']=time.time_ns()
    (root/'run.json').write_text(json.dumps(meta,indent=2)+'\n')
if __name__=='__main__':main()
