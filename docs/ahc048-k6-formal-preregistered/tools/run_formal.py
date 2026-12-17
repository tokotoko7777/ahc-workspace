#!/usr/bin/env python3
"""AHC048 K6 formal runner. The approval flag is not itself authorization."""
from pathlib import Path
import argparse,csv,hashlib,json,multiprocessing as mp,os,re,resource,subprocess,sys,time
HERE=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(HERE/'src'))
from replay import replay
from replay_bits import replay_bits
S=(1<<63)-1
SOURCE='c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919'
BINARY='61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490'
VIS='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
MODE=('k6-portfolio','0')
TAGS=('file seed input_sha K T D worker status wall cpu out_sha err_sha judge_sha cost official independent_bits independent_bfs '
      'pours ops error k6_eligible k6_ready k6_done k6_hash k6_ops k6_pours k6_wraps k6_choice k6_score k6_old '
      'k6_outer k6_line k6_leaf k6_charge k6_polls k6_stop k5_eligible k5_trace k5_done19 k5_done38 k5_choice k5_actual '
      'k4_eligible k4_choice k4_done19 k4_done38 legacy_ready moving_ready old_done old_called old_plan_hash old_policy_hash').split()
sha=lambda b:hashlib.sha256(b).hexdigest()
def tab(p):return list(csv.DictReader(p.open()))
def timecpu():
    z=resource.getrusage(resource.RUSAGE_CHILDREN)
    return z.ru_utime+z.ru_stime
def trace(b,tag,required=True):
    rr=[r.split()[1:] for r in b.decode().splitlines() if r.startswith(tag+' ')]
    if not rr and not required:return None
    assert len(rr)==1,(tag,len(rr))
    return {k:int(v) if re.fullmatch('-?[0-9]+',v) else v for k,v in zip(rr[0][::2],rr[0][1::2],strict=True)}
def auth():
    assert os.environ.get('K6_FORMAL_APPROVAL')=='approved' and os.environ.get('K6_FORMAL_LOCK')=='held'
    assert sha((HERE/'src/k6_optin_single.cpp').read_bytes())==SOURCE
    assert sha((HERE/'bin/BD-optin').read_bytes())==BINARY
    assert sha((HERE/'bin/official-vis').read_bytes())==VIS
def single(x,d,worker,mode):
    inp=Path(x['input_path']).resolve();data=inp.read_bytes();f=x['file']
    N,K,H,T,D=map(int,data.splitlines()[0].split())
    assert (N,K,H,T,D)==(20,int(x['K']),1000,int(x['T']),int(x['D'])) and sha(data)==x['input_sha']
    r={k:0 for k in TAGS}
    r.update({k:x[k] for k in ('file','seed','input_sha','K','T','D')})
    r.update(worker=worker,status='ok',k6_eligible=int(K==6 and T>=16006),
             k5_eligible=int(K==5 and T>=14005),k4_eligible=int(K==4 and T>=12004))
    before=timecpu();start=time.monotonic_ns()
    try:
        h=subprocess.run([HERE/'bin/BD-optin',*MODE],input=data,capture_output=True,timeout=3.15)
        if h.returncode:r['status']='exit'
    except subprocess.TimeoutExpired as ex:
        h=ex;r['status']='timeout'
    wall=(time.monotonic_ns()-start)*1e-9
    r.update(wall=f'{wall:.9f}',cpu=f'{timecpu()-before:.9f}')
    ob,eb=h.stdout or b'',h.stderr or b''
    r.update(out_sha=sha(ob),err_sha=sha(eb))
    out=d/(f+'.out');out.write_bytes(ob);(d/(f+'.err')).write_bytes(eb)
    judge=b'';errors=[]
    if r['status']=='ok':
        try:
            v=subprocess.run([HERE/'bin/official-vis',inp,out],cwd=d,capture_output=True,timeout=18)
            judge=v.stdout
            if v.stderr:(d/(f+'.judge-err')).write_bytes(v.stderr)
            assert v.returncode==0 and re.fullmatch(rb'Score = (\d+)\s*',judge)
            r['official']=int(re.fullmatch(rb'Score = (\d+)\s*',judge)[1]);assert r['official']>0
        except Exception as e:errors.append(('official',repr(e)))
        variants={}
        for key,func in (('independent_bits',replay_bits),('independent_bfs',replay)):
            try:
                z=func(data,ob);r[key]=z[0];variants[key]=z
            except Exception as e:errors.append((key,repr(e)))
        try:
            t=trace(eb,'TRACE048');k4=trace(eb,'K4DUAL');k5=trace(eb,'K5PILOT',False);k6=trace(eb,'K6PILOT',False)
            rd=trace(eb,'RENDER048');run=trace(eb,'RUN048')
            assert t['fixed']==0 and k4['arm']==3 and k4['applicable']==r['k4_eligible']
            assert bool(k5)==bool(r['k5_eligible']) and bool(k6)==bool(r['k6_eligible'])
            assert k4['old']==run['actual']
            if not k4['applicable']:
                assert k4['chosen']==k4['q19_done']==k4['q38_done']==k4['build_us']==0
                assert k4['q19']==k4['q38']==S
            assert k4['chosen'] in (0,19,38)
            pred=k4['q'+str(k4['chosen'])] if k4['chosen'] else run['actual']
            r.update(k4_choice=k4['chosen'],k4_done19=k4['q19_done'],k4_done38=k4['q38_done'],
                     old_done=t['completed'],old_called=t['called'],old_plan_hash=t['integer_hash'],old_policy_hash=t['candidate_hash'],
                     legacy_ready=rd['legacy'],moving_ready=rd['moving'])
            if k5:
                assert k5['arm']==3 and k5['old']==pred and not k4['applicable']
                q=min(pred,k5['q19'],k5['q38'])
                chosen=0 if q==pred else 19 if q==k5['q19'] else 38
                assert q==k5['actual'] and chosen==k5['chosen']
                for j in (19,38):
                    if k5[f'q{j}']<S:
                        assert k5[f'n{j}']==1000 and k5[f'ops{j}']<=min(T,14005) and 1000<=k5[f'pours{j}']<=1004
                r.update(k5_trace=1,k5_done19=k5['n19'],k5_done38=k5['n38'],k5_choice=chosen,k5_actual=q)
                pred=q
            if k6:
                assert k6['arm']==2 and k6['old']==pred and not k4['applicable'] and not k5
                assert k6['ready'] in (0,1) and 0<=k6['done']<=1000
                if k6['ready']:
                    assert k6['score']<S and k6['done']==1000 and k6['spine']==3 and k6['stop']=='complete'
                    assert 1000<=k6['pours']<=1005 and 0<k6['ops']<=min(T,16006)
                else:assert k6['score']==S
                chosen=30 if k6['ready'] and k6['score']<pred else 0
                assert k6['chosen']==chosen and k6['actual']==(k6['score'] if chosen else pred)
                r.update(k6_choice=chosen)
                for a in ('ready','done','hash','ops','pours','wraps','score','old','outer','line','leaf','charge','polls','stop'):
                    r['k6_'+a]=k6[a]
                if chosen and not errors:
                    a=variants['independent_bits'];assert a[1]==k6['pours'] and a[2]==k6['ops'] and a[6]==0 and abs(a[7])<1e-7
                pred=k6['actual']
            assert not errors and pred==r['official']
            a,b=variants['independent_bits'],variants['independent_bfs']
            assert a[:3]==b[:3] and a[0]==r['official'] and H<=a[1] and 0<a[2]<=T
            r.update(cost=a[0],pours=a[1],ops=a[2],error=f'{a[-1]:.16g}')
        except Exception as e:errors.append(('trace_or_score',repr(e)))
        if errors:r['status']='verification-failed'
        elif wall>=3.:r['status']='wall-over-3'
        elif mode=='solo' and wall>2.60:r['status']='solo-wall-guard'
    if r['status']!='ok':r['cost']=0
    r['judge_sha']=sha(judge);(d/(f+'.judge')).write_bytes(judge)
    if errors:(d/(f+'.check-error')).write_text(json.dumps(errors)+'\n')
    return r
def worker(core,d,mode,rows):
    os.sched_setaffinity(0,{core});assert os.sched_getaffinity(0)=={core}
    d=d/f'worker-{core}';d.mkdir()
    with (d/'results.csv').open('x') as f:
        w=csv.DictWriter(f,TAGS,lineterminator='\n');w.writeheader()
        for j,k in enumerate(rows,1):
            r=single(k,d,core,mode);w.writerow(r);f.flush()
            if j%25==0 or j==len(rows) or r['status']!='ok':
                print(core,j,'/',len(rows),r['file'],r['status'],flush=True)
    (d/'resource.json').write_text(json.dumps({'core':core,'peak_child_kib_including_judge':resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss})+'\n')
def main():
    p=argparse.ArgumentParser()
    p.add_argument('mode',choices=('solo','batch'));p.add_argument('manifest',type=Path);p.add_argument('out',type=Path)
    p.add_argument('--verified-solo',type=Path)
    a=p.parse_args();auth();z=tab(a.manifest);n=9 if a.mode=='solo' else 2000
    assert len(z)==len({r['input_sha'] for r in z})==n
    if a.mode=='batch':
        assert a.verified_solo and json.loads(a.verified_solo.read_bytes())['pass_solo']
        assert [v['file'] for v in z]==[f'{i:04d}' for i in range(n)]
        assert sum(int(r['K'])==6 and int(r['T'])>=16006 for r in z)==74
    cores=[6] if a.mode=='solo' else list(range(7))
    assert set(cores)<=os.sched_getaffinity(0)
    out=a.out.resolve();out.mkdir(exist_ok=False)
    d=dict(n=n,cores=cores,cli=MODE,source_sha=SOURCE,binary_sha=BINARY,vis_sha=VIS,manifest_sha=sha(a.manifest.read_bytes()),
           start_ns=time.time_ns(),mode=a.mode,single_core=a.mode=='solo')
    (out/'run.json').write_text(json.dumps(d,indent=2)+'\n')
    if a.mode=='solo':
        worker(cores[0],out,'solo',z)
        x=tab(out/'worker-6/results.csv')
        add=[r for r in x if int(r['k6_eligible'])]
        stale=[r for r in x if int(r['k5_eligible'])]
        four=[r for r in x if int(r['k4_eligible'])]
        complete=len(add)==2 and all(r['k6_ready']=='1' and r['k6_done']=='1000' for r in add)
        protect=len(stale)==len(four)==1 and all(r['k5_done19']==r['k5_done38']=='1000' for r in stale) and all(r['k4_done19']==r['k4_done38']=='1000' for r in four)
        proof=dict(n=len(x),valid=sum(r['status']=='ok' for r in x),complete_q30=complete,old_active_completed=protect,
                   max_wall=max(float(r['wall']) for r in x))
        proof['pass_solo']=proof['n']==proof['valid']==9 and proof['max_wall']<=2.60 and complete and protect
        (out/'solo.json').write_text(json.dumps(proof,indent=2)+'\n');print(json.dumps(proof),flush=True)
        d['ended_ns']=time.time_ns();(out/'run.json').write_text(json.dumps(d,indent=2)+'\n')
        assert proof['pass_solo'],'do not start formal batch after a failed solo'
    else:
        proc=[]
        for i,c in enumerate(cores):
            w=mp.Process(target=worker,args=(c,out,'batch',z[i::len(cores)]));w.start();proc.append(w)
        for w in proc:w.join()
        d.update(ended_ns=time.time_ns(),worker_exit=[w.exitcode for w in proc])
        (out/'run.json').write_text(json.dumps(d,indent=2)+'\n')
        assert all(w.exitcode==0 for w in proc),'partial batch, do not rerun/replace'
if __name__=='__main__':main()
