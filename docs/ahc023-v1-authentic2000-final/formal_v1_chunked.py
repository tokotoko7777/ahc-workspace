#!/usr/bin/env python3
"""AHC023 official2,000: dry-run unless a separate authorization is present."""
import argparse,csv,fcntl,gzip,hashlib,io,json,os,re,resource,signal,statistics,subprocess,sys,time
from collections import Counter
from datetime import datetime,timezone
from decimal import Decimal,ROUND_HALF_UP
from pathlib import Path
HERE=Path(__file__).resolve().parent
P=json.loads((HERE/'PLAN_PINS.json').read_text())
SHARDS=json.loads((HERE/'PRIOR_GIT_BLOBS.json').read_text())
sha=lambda b:hashlib.sha256(b).hexdigest()
utc=lambda:datetime.now(timezone.utc)
def body(path:Path)->bytes:
    assert path.is_file() and not path.is_symlink(),path
    return path.read_bytes()
def checked(path:Path,target:str)->bytes:
    b=body(path)
    assert sha(b)==target,(path,sha(b),target)
    return b
def payload(path:Path,data:dict):
    t=path.with_name(path.name+'.tmp')
    with t.open('x') as h:
        json.dump(data,h,indent=2,sort_keys=True);h.write('\n');h.flush();os.fsync(h.fileno())
    os.replace(t,path)
def csvrows(b:bytes):
    return csv.reader(io.StringIO(b.decode('utf-8'),newline=''))
def prior(meta:Path,seeds:list[int])->list[dict]:
    allrows={}
    assert len(SHARDS)==13
    for f,h,header in SHARDS:
        b=body(meta/Path(f).name)
        assert hashlib.sha1(('blob '+str(len(b))+'\0').encode()+b).hexdigest()==h,(f,h)
        c=csv.DictReader(io.StringIO(b.decode('utf-8'),newline=''))
        assert ','.join(c.fieldnames or [])==header
        for z in c:
            file=Path(z['file']).stem
            assert re.fullmatch(r'[0-9]{4}',file) and file not in allrows
            assert int(z['d'])==seeds[int(file)]%4+1 and int(z['seed'])==seeds[int(file)]
            assert re.fullmatch(r'[a-f0-9]{64}',z['input_sha256']) and re.fullmatch(r'[a-f0-9]{64}',z['output_sha256'])
            assert 0<int(z['candidate'])<=10**6 and int(z['candidate'])%25==0
            assert Decimal(0)<Decimal(z['wall_s'])<Decimal(2)
            z['file']=file;allrows[file]=z
    assert set(allrows)=={f'{i:04}' for i in range(2000)}
    z=[allrows[f'{i:04}'] for i in range(2000)]
    assert len({a['input_sha256'] for a in z})==2000
    assert sum(int(a['candidate']) for a in z)==P['older_score_sum']
    w=max(Decimal(a['wall_s']) for a in z)
    assert w.quantize(Decimal('.000001'),rounding=ROUND_HALF_UP)==Decimal(str(P['older_maximum_reported_wall_s']))
    return z
def official(meta:Path)->list[tuple[int,str]]:
    b=checked(meta/'result.csv',P['score_metadata'][1])
    j=json.loads(checked(meta/'rank.json',P['rank_metadata'][1]))
    c=csvrows(b);header=next(c);assert header[0]=='raw' and len(header)==3
    result=[]
    for r in c:
        assert len(r)==2001 and r[0]
        s=sum(max(0,int(x)) for x in r[1:])
        assert s%25==0
        result.append((s,r[0]))
    assert len(result)==len({a[1] for a in result})==909
    rr=sorted(result,reverse=True)
    actual=sorted((q['Place'],q['UserScreenName']) for q in j if 1<=q['Place']<=3)
    assert actual==[(1,'sugim48'),(2,'hogloid'),(3,'saharan')]
    assert rr[:3]==[(1782120500,'sugim48'),(1776729900,'hogloid'),(1776406550,'saharan')]
    assert rr[0]==(P['official_leader']['total'],P['official_leader']['handle'])
    return rr
def verify_inputs(a,meta:Path,reference:list[dict],seeds:list[int],gen:Path)->str:
    inp=meta/'input.csv'
    raw=checked(inp,P['input_metadata'][1])
    # Header and published metadata are not the raw solver inputs. Require
    # exact keyed fields rather than silently interpreting a changed schema.
    rd=csv.DictReader(io.StringIO(raw.decode('utf-8-sig'),newline=''))
    fields={k.lower():k for k in (rd.fieldnames or [])}
    for k in ('seed','d','l'):assert k in fields,(k,fields)
    indexfields=[k for k in ('file','filename','id','index','case','testcase','path','name') if k in fields]
    metaRows=list(rd);assert len(metaRows)==2000
    manifest=a.work/'inputs.json'
    if manifest.exists():
        info=json.loads(body(manifest))
        assert info['input_metadata_sha']==P['input_metadata'][1] and info['seed_sha']==P['seed_file'][1]
        assert info['gen_sha']==P['generator_sha256']
        assert info['raw_hashes']==[o['input_sha256'] for o in reference]
        assert (a.work/'in').is_dir() and not (a.work/'in').is_symlink()
        return sha(body(manifest))
    assert not (a.work/'in').exists(), 'a previously interrupted generation requires root review'
    session=subprocess.run([gen,'--dir',a.work/'in',meta/'seeds.txt'],capture_output=True,timeout=300)
    assert session.returncode==0,(session.returncode,session.stderr[-1500:])
    assert len(list((a.work/'in').glob('*.txt')))==2000
    for i,(seed,pub,old) in enumerate(zip(seeds,metaRows,reference,strict=True)):
        f=f'{i:04}'
        assert int(pub[fields['seed']])==seed and int(pub[fields['d']])==seed%4+1
        for key in indexfields:
            tok=Path(pub[fields[key]]).stem
            assert tok.isdigit() and int(tok)==i,(key,tok,i)
        b=checked(a.work/'in'/(f+'.txt'),old['input_sha256'])
        tokens=b.split()
        assert tuple(map(int,tokens[:3]))==(100,20,20)
        crops=int(tokens[43]);works=list(map(int,tokens[44:]))
        assert len(works)==2*crops
        area=sum(y-x+1 for x,y in zip(works[::2],works[1::2],strict=True))
        assert area==int(old['crop_area'])==int(pub[fields['l']])
    payload(manifest,dict(input_metadata_sha=P['input_metadata'][1],seed_sha=P['seed_file'][1],
        gen_sha=P['generator_sha256'],raw_hashes=[x['input_sha256'] for x in reference]))
    return sha(body(manifest))
def time_solver(exe:Path,inp:Path,case:Path)->dict:
    """No independent-run output comparison. Save evidence before scoring."""
    mi=P['memory_kib']*1024
    with inp.open('rb') as i,(case/'out.txt').open('xb') as o,(case/'stderr.txt').open('xb') as e:
        start=time.perf_counter_ns()
        pid=os.fork()
        if pid==0:
            try:
                os.dup2(i.fileno(),0);os.dup2(o.fileno(),1);os.dup2(e.fileno(),2)
                resource.setrlimit(resource.RLIMIT_AS,(mi,mi))
                resource.setrlimit(resource.RLIMIT_FSIZE,(32*1024*1024,32*1024*1024))
                os.execv(exe,[str(exe)])
            except BaseException:
                os._exit(127)
        timed=False
        while True:
            x,s,ru=os.wait4(pid,os.WNOHANG)
            if x:break
            if (time.perf_counter_ns()-start)>2_200_000_000:
                os.kill(pid,signal.SIGKILL);x,s,ru=os.wait4(pid,0);timed=True;break
            time.sleep(.001)
        wall=(time.perf_counter_ns()-start)/1e6
    return dict(wall_ms=round(wall,4),cpu_ms=round((ru.ru_utime+ru.ru_stime)*1000,4),
                peak_rss_kib=ru.ru_maxrss,rc=os.waitstatus_to_exitcode(s),timed_kill=timed,
                output_sha256=sha(body(case/'out.txt')),stderr_sha256=sha(body(case/'stderr.txt')))
def main():
    assert __debug__ and sys.platform.startswith('linux')
    cmd=argparse.ArgumentParser()
    cmd.add_argument('--plan-only',action='store_true')
    cmd.add_argument('--authorize',type=Path)
    cmd.add_argument('--fresh-summary',type=Path,default=Path('stage/ahc023-fresh64-v1-outcome/SUMMARY.json'))
    cmd.add_argument('--fresh-seeds',type=Path,default=Path('run/fresh64-v1/seeds.txt'))
    cmd.add_argument('--official-meta',type=Path,default=Path('run/auth-v1-official-metadata'))
    cmd.add_argument('--prior-meta',type=Path,default=Path('run/auth-v1-old-metadata'))
    cmd.add_argument('--work',type=Path,default=Path('run/v1-authentic2000'))
    cmd.add_argument('--replay-src',type=Path,default=Path('src/replay.py'))
    cmd.add_argument('--binary',type=Path,default=Path('run/candidate-reroute-v1'))
    cmd.add_argument('--source',type=Path,default=Path('pub/candidate_reroute_v1.cpp'))
    cmd.add_argument('--gen',type=Path,default=Path('run/native/exact-target/release/gen'))
    cmd.add_argument('--vis',type=Path,default=Path('run/native/exact-target/release/vis'))
    cmd.add_argument('--lock',type=Path,default=Path('../ahc-research-recovery-20261217/benchmark.lock'))
    cmd.add_argument('--max-new-cases',type=int,default=25)
    a=cmd.parse_args()
    assert 1<=a.max_new_cases<=25
    # This is the only branch used to check the script before approval.
    if a.plan_only:
        print(json.dumps(dict(mode='read-only plan; no official seed/input/output accessed',pins=P),indent=2));return
    assert a.authorize is not None, 'explicit separate root approval is required'
    signed=body(a.authorize)
    A=json.loads(signed)
    assert A['explicit_parent_approval_for_authentic_2000'] is True
    assert A['plan_pins_sha256']==sha(body(HERE/'PLAN_PINS.json'))
    assert A['v1_source_sha256']==P['candidate_source_sha256']
    assert A['official_seed_file_sha256']==P['seed_file'][1]
    fresh=checked(a.fresh_summary,A['fresh_summary_sha256']);G=json.loads(fresh)
    assert G['status']=='one_time_gate_passed' and G['freezes']==P['candidate_freeze_sha256']
    assert set(G['criteria'].values())=={True} and G['size']==64 and not G['formal_2000_opened']
    freshSeeds=set(map(int,checked(a.fresh_seeds,G['fresh_seeds_sha']).split()));assert len(freshSeeds)==64
    for x,d in [(a.binary,'candidate_binary'),(a.source,'candidate_source'),(a.gen,'generator'),(a.vis,'visualizer'),(a.replay_src,'python_replay')]:
        checked(x,P[d+'_sha256'])
    K=a.lock.stat()
    assert os.sched_getaffinity(0)=={P['cpu']} and [K.st_dev,K.st_ino]==P['lock_device_inode']
    cutoff=datetime.fromisoformat(P['measurement_cutoff_utc'])
    assert utc()<cutoff
    a.work=a.work.resolve()
    a.work.mkdir(exist_ok=True);want=sha(signed)
    progress=a.work/'approval.json'
    if progress.exists():assert json.loads(body(progress))['approval_sha256']==want
    else:payload(progress,dict(approval_sha256=want,started=utc().isoformat()))
    seeds=list(map(int,checked(a.official_meta/'seeds.txt',P['seed_file'][1]).split()))
    assert len(seeds)==len(set(seeds))==2000 and not(set(seeds)&freshSeeds)
    assert Counter(x%4+1 for x in seeds)=={1:500,2:500,3:500,4:500}
    old=prior(a.prior_meta,seeds)
    rank=official(a.official_meta)
    verify_inputs(a,a.official_meta,old,seeds,a.gen.resolve())
    import importlib.util
    spec=importlib.util.spec_from_file_location('independent_replay',a.replay_src)
    m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
    measurements=a.work/'cases';measurements.mkdir(exist_ok=True)
    rows=[];begin=time.monotonic();waited=0.0
    saved_here=0
    with a.lock.open('rb') as lock:
        assert [os.fstat(lock.fileno()).st_dev,os.fstat(lock.fileno()).st_ino]==P['lock_device_inode']
        for ref in old:
            n=ref['file']; c=measurements/n; inp=a.work/'in'/(n+'.txt')
            if (c/'result.json').exists():
                saved=json.loads(body(c/'result.json'))
                assert saved['input_sha256']==ref['input_sha256'] and saved['file']==n and saved['valid']
                assert saved['output_sha256']==sha(body(c/'out.txt'))
                rows.append(saved);continue
            if utc()>=cutoff:
                print(json.dumps(dict(status='cutoff partial; no official total',legal_done=len(rows))),flush=True);return
            t=time.monotonic();fcntl.flock(lock,fcntl.LOCK_EX);waited+=time.monotonic()-t
            try:
                if utc()>=cutoff:
                    print(json.dumps(dict(status='cutoff partial; no official total',legal_done=len(rows))),flush=True);return
                b=checked(inp,ref['input_sha256'])
                ran=c/'solver-complete.json'
                if not c.exists():
                    c.mkdir(exist_ok=False)
                    payload(c/'started.json',dict(file=n,utc=utc().isoformat(),input_sha256=ref['input_sha256'],approval=want))
                    r=time_solver(a.binary.resolve(),inp,c)
                    payload(ran,r)
                else:
                    assert ran.exists(), (n,'incomplete solver invocation: no silent unmeasured repeat')
                    r=json.loads(body(ran))
                assert r['rc']==0 and not r['timed_kill'] and r['wall_ms']<P['official_wall_ms_exclusive'] and r['peak_rss_kib']<P['memory_kib'],(n,r)
                y=checked(c/'out.txt',r['output_sha256'])
                score,area,early,placed=m.replay(b,y)
                official_judge=subprocess.run([a.vis.resolve(),inp,c/'out.txt'],cwd=c,capture_output=True,timeout=5,check=True)
                (c/'judge.txt').write_bytes(official_judge.stdout)
                assert official_judge.stdout==f'Score = {score}\n'.encode() and not official_judge.stderr and score==25*area
                row=dict(file=n,seed=int(ref['seed']),d=int(ref['d']),input_sha256=ref['input_sha256'],
                         official_score=score,independent_score=score,raw_area=area,early=early,placed=placed,
                         old_legal_score=int(ref['candidate']),valid=True,**r)
                payload(c/'result.json',row);rows.append(row)
                saved_here+=1
                if len(rows)%25==0:print(json.dumps(dict(legal_done=len(rows),wait_s=round(waited,4),invocation_elapsed_s=round(time.monotonic()-begin,4))),flush=True)
            finally:fcntl.flock(lock,fcntl.LOCK_UN)
            time.sleep(.06)
            if len(rows)<2000 and saved_here==a.max_new_cases:
                print(json.dumps(dict(status='clean_batch_complete',legal_done=len(rows),newly_saved=saved_here,wait_s=round(waited,4),invocation_elapsed_s=round(time.monotonic()-begin,4))),flush=True)
                return
    assert len(rows)==2000
    total=sum(x['official_score'] for x in rows)
    assert total==sum(x['independent_score'] for x in rows)
    gap=[x['official_score']-x['old_legal_score'] for x in rows]
    wall=[x['wall_ms'] for x in rows]
    clean= max(wall)<P['readiness_wall_ms_exclusive']
    ts=sum(x[0]>total for x in rank)
    at=sum(x[0]==total for x in rank)
    result=dict(legal_count=2000,official_score_total=total,old_sealed_score=P['older_score_sum'],
        gain=sum(gap),wins=sum(x>0 for x in gap),ties=sum(x==0 for x in gap),losses=sum(x<0 for x in gap),min_delta=min(gap),
        maximum_wall_ms=max(wall),median_wall_ms=statistics.median(wall),maximum_rss_kib=max(x['peak_rss_kib'] for x in rows),
        new_readiness_guard=clean,first_total=rank[0][0],official_winner=rank[0][1],first_gap=rank[0][0]-total,
        total_score_position_equivalent=1+ts,other_tied_rows=at,
        strictly_beats_official_first=(total>rank[0][0] and clean),first_total_tie=total==rank[0][0],
        official_submission=False,by_d={d:sum(row['official_score'] for row in rows if row['d']==d) for d in range(1,5)})
    if not (a.work/'SUMMARY.json').exists():
        (a.work/'all-rows.json.gz').write_bytes(gzip.compress(json.dumps(rows).encode(),mtime=0))
        payload(a.work/'SUMMARY.json',result)
    print(json.dumps(result,indent=2))
if __name__=='__main__':main()
