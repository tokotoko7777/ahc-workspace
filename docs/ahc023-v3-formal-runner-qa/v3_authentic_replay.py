#!/usr/bin/env python3
"""Draft only: frozen V3, historical 2,000, only behind a future exact approval."""
from pathlib import Path
from collections import Counter
from datetime import datetime,timezone
import argparse,csv,fcntl,gzip,io,json,re,statistics,subprocess,time
import v3_prospective_harness as H
V1=Path('stage/ahc023-v1-authentic2000-final')
V1I=Path('stage/ahc023-v1-authentic2000-independent')
AUTH_P=Path('stage/ahc023-authentic2000-v1-plan')
W=Path('run/v3-authentic2000')
I=Path('run/v1-authentic2000/in')
D=Path('run/auth-v1-official-metadata')
S=Path('stage/ahc023-v3-formal-design')
F=Path('run/fresh64-v3')
FQ=Path('stage/ahc023-v3-prospective64-final')
CRITERIA={'envelope_relative','wins','worst_relative','positive_without_best','d_group'}
PIN=dict(source='61cf09be33440a938683012a0555984365b207d495b73d28886602b197515b12',
  binary='ee48cc74d9fecb6655be88faf01b60a4b7c88f4a0079a476a1fb305e00b975c4',
  cpu_identity='e608daa8be2c9ae385dfa06d075eb24e7b5354821d9f058c33e0d9acdf2a24eb',
  v1_pack='459e92daca9a7d65a0295cde79140b20f2b59efb0197adaed368f26543fec2ca',
  v1_independent_pack='fb46771e8d958461a1b0449730ba7539ae6960c2b2556d0d0c11515f2553f1da',
  design='2462c880e16fbb7ae3b6e92c2b42f800fe3590f77a43af11f33285c7e7366f3c',
  fresh_harness='88faa1cecc9e90485b8abf513d3cc78ba5881b5d97a4f0836b7c73bc16fcdc8f',
  v1_summary='1ab368514693f5838e0e321a10e5902ab4ea338d6af994195910c23ca267204e',
  input_manifest='6c584ac1df523382e0b3d86eeee3e6100b666224f01b9aec685390cb720a9676',
  input_table='de78cad24af836d7727a489f960bbca2936037a2e36488ef76bbda4a7d49f49a',
  seeds='0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32',
  rank_raw='34fbe2ecf682d2d6bc6472dff1e636911bca02cd937f627db678ca1cf53acd00',
  rank_official='97df4a903cf473797b8e01cae62e30796da0fd76d3d960314fc8d5cede8e469e',
  official_vis='71346accd2bed747b9317b4bc3e499d6d4d3457324309d48a5cee87d091ec9c4',
  independent_replay='083fdaa19c02b4b2b26578a32d6604681ab70cb9f072d22c14f595d0c3938928',
  v1_total=1698134600,original_leader='sugim48',original_first=1782120500)
ST=Path('pub/candidate_composed_v3.cpp')
EXE=Path('run/candidate-composed-v3')
LOCKID=[65040,1222241]
CUTOFF=datetime.fromisoformat('2026-12-18T08:55:00+00:00')
NOW=lambda:datetime.now(timezone.utc)

def checked(path,sha):
    assert path.is_file() and not path.is_symlink(),path
    b=path.read_bytes();assert H.sha(b)==sha,path
    return b

def ints(path,key):return list(map(int,checked(path,PIN[key]).split()))

def check_gate(sl,seal,fresh,packed):
    assert sl['status']=='prospective_gate_passed' and not sl['protected_formal_opened']
    assert set(sl['criteria'])==CRITERIA and set(sl['criteria'].values())=={True}
    assert set(sl['timing'])==set(H.NAMES)
    for r in sl['timing'].values():
        assert 0<r['median_wall_ms']<=r['max_wall_ms']<1900 and 0<r['max_rss_kib']<1048576
    assert sl['wins']+sl['ties']+sl['losses']==64 and 42<=sl['wins']<=64
    assert set(packed['arm_roles'])==set(H.NAMES) and packed['criteria']==sl['criteria']
    assert packed['cohort_hash']==seal['cohort_sha256'] and not packed['formal_v3_inputs_opened']
    assert len(fresh)==64 and Counter(v['d'] for v in fresh)=={d:16 for d in range(1,5)}
    for k in ('seed','input_sha256','normalized_sha256'):
        assert len({v[k] for v in fresh})==64
    for i,v in enumerate(fresh):
        assert v['file']==f'{i:04d}' and v['d']==v['seed']%4+1

def approve(path):
    # This check comes before any use of old raw bodies or score shards.
    assert path is not None,'separate explicit formal approval required'
    raw=path.read_bytes();a=json.loads(raw)
    assert a['explicit_parent_approval_frozen_v3_authentic2000'] is True
    assert a['scope']=='v3_authentic_local_2000_no_submission'
    for k in ('source','binary','design','v1_pack','input_manifest','seeds','cpu_identity'):
        assert a[k]==PIN[k],k
    assert a['runner_sha256']==H.shaf(Path(__file__))
    assert re.fullmatch('[0-9a-f]{40}',a['design_git_readback_commit'])
    assert re.fullmatch('[0-9a-f]{40}',a['fresh_gate_git_readback_commit'])
    assert a['cutoff_utc']==CUTOFF.isoformat() and NOW()<CUTOFF
    assert H.digests(S)==PIN['design'] and H.cpu_pin()==PIN['cpu_identity']
    assert H.os.sched_getaffinity(0)=={8}
    l=H.LOCK.stat();assert [l.st_dev,l.st_ino]==LOCKID
    checked(Path(H.__file__),PIN['fresh_harness'])
    summary=json.loads(checked(F/'SUMMARY.json',a['gate_summary_sha256']))
    assert H.digests(FQ)==a['gate_pack_sha256']
    checked(FQ/'SUMMARY.json',a['gate_summary_sha256'])
    seal=H.load(F/'issuance.json')
    assert seal['cohort_sha256']==a['gate_cohort_sha256'] and seal['state']=='sealed_ready'
    fresh=json.loads(checked(F/'manifest.json',seal['cohort_sha256']))
    check_gate(summary,seal,fresh,H.load(FQ/'INDEPENDENT_INTEGER.json'))
    checked(ST,PIN['source']);checked(EXE,PIN['binary'])
    checked(H.VIS,PIN['official_vis']);checked(H.SCORE,PIN['independent_replay'])
    return a,H.sha(raw),fresh

def references(fresh):
    seeds=ints(D/'seeds.txt','seeds')
    assert len(seeds)==len(set(seeds))==2000 and Counter(x%4+1 for x in seeds)=={d:500 for d in range(1,5)}
    assert not(set(seeds)&{v['seed'] for v in fresh})
    manifest=json.loads(checked(H.AUTHENTIC,PIN['input_manifest']))
    raw=manifest['raw_hashes'];assert len(raw)==len(set(raw))==2000
    assert manifest['seed_sha']==PIN['seeds'] and manifest['input_metadata_sha']==PIN['input_table']
    assert not(set(raw)&{v['input_sha256'] for v in fresh})
    old_fresh=H.load(H.NAMED)
    assert len(old_fresh)==64 and not(set(seeds)&{int(r['seed']) for r in old_fresh})
    assert not(set(raw)&{v['input_sha'] for v in old_fresh})
    checked(D/'input.csv',PIN['input_table'])
    assert H.digests(V1)==PIN['v1_pack'] and H.digests(V1I)==PIN['v1_independent_pack']
    s=json.loads(checked(V1/'SUMMARY.json',PIN['v1_summary']))
    assert s['official_score_total']==PIN['v1_total'] and s['legal_count']==2000
    verified=H.load(V1I/'VERIFIED.json')
    assert verified['raw_inputs_rehashed']==verified['constructed_legal_tapes']==2000 and verified['candidate']==PIN['v1_total']
    ref=[]
    for i in range(20):
        b=gzip.decompress((V1/f'cases-{i:02d}.csv.gz').read_bytes())
        for r in csv.DictReader(io.StringIO(b.decode())):
            j=len(ref)
            assert r['file']==f'{j:04d}' and int(r['seed'])==seeds[j] and int(r['d'])==seeds[j]%4+1
            assert r['input_sha256']==raw[j] and r['valid'] in ('True','true','1')
            v=int(r['official_score']);assert v==int(r['independent_score'])==25*int(r['raw_area'])
            ref.append(dict(file=r['file'],seed=seeds[j],d=seeds[j]%4+1,input_sha256=raw[j],previous_v1=v,original_candidate=int(r['old_legal_score'])))
    assert len(ref)==2000 and sum(v['previous_v1'] for v in ref)==PIN['v1_total']
    assert sum(v['original_candidate'] for v in ref)==1614347600
    return ref

def old_rank():
    raw=checked(D/'result.csv',PIN['rank_raw']);official=json.loads(checked(D/'rank.json',PIN['rank_official']))
    cr=csv.reader(io.StringIO(raw.decode(),newline=''));head=next(cr);assert head[0]=='raw' and len(head)==3
    order=[]
    for r in cr:
        assert len(r)==2001 and r[0]
        val=sum(max(0,int(x)) for x in r[1:]);assert val%25==0
        order.append((val,r[0]))
    assert len(order)==len({x[1] for x in order})==909
    order.sort(reverse=True)
    lead=[r['UserScreenName'] for r in official if r['Place']==1]
    assert lead==[PIN['original_leader']] and order[0]==(PIN['original_first'],PIN['original_leader'])
    return order

def reading_case(c,ref,scope):
    start=H.load(c/'started.json');assert start['case']==ref['file'] and start['scope_sha256']==scope
    assert start['input_sha256']==ref['input_sha256']
    clk=H.load(c/'solver-complete.json')
    assert clk['rc']==0 and not clk['timed_kill'] and clk['wall_ms']<1900 and clk['rss_kib']<1048576
    checked(c/'out.txt',clk['out_sha256']);checked(c/'stderr.txt',clk['stderr_sha256'])
    return clk

def verified(c,ref,scope):
    r=H.load(c/'result.json');clk=reading_case(c,ref,scope)
    assert all(r[k]==v for k,v in ref.items()) and r['scope_sha256']==scope
    assert all(r[k]==v for k,v in clk.items())
    assert r['official']==r['independent']==r['credited_days']*25
    assert (c/'judge.txt').read_bytes()==f'Score = {r["official"]}\n'.encode()
    return r

def aggregate(order,rows,scope):
    assert len(rows)==2000
    new=sum(q['official'] for q in rows);old=sum(q['previous_v1'] for q in rows)
    assert new==sum(q['independent'] for q in rows) and old==PIN['v1_total']
    changes=[q['official']-q['previous_v1'] for q in rows]
    result=dict(scope_sha256=scope,cases=2000,native_legal=2000,independent_legal=2000,score=new,
        v1_reference=old,delta=new-old,wins=sum(x>0 for x in changes),ties=sum(x==0 for x in changes),losses=sum(x<0 for x in changes),worst_delta=min(changes),
        original_first=order[0][0],original_leader=order[0][1],gap=order[0][0]-new,
        rank_equivalent=1+sum(x>new for x,_ in order),other_tied_rows=sum(x==new for x,_ in order),
        strict_historical_first_exceeded=new>order[0][0],tied_historical_first=new==order[0][0],official_submission=False,
        max_wall_ms=max(x['wall_ms'] for x in rows),median_wall_ms=statistics.median(x['wall_ms'] for x in rows),
        max_rss_kib=max(x['rss_kib'] for x in rows),
        d={d:dict(cases=sum(x['d']==d for x in rows),v3=sum(x['official'] for x in rows if x['d']==d),v1=sum(x['previous_v1'] for x in rows if x['d']==d)) for d in range(1,5)})
    assert not (W/'SUMMARY.json').exists() and not (W/'all-rows.json.gz').exists()
    with (W/'all-rows.json.gz').open('xb') as f:
        f.write(gzip.compress(json.dumps(rows).encode(),mtime=0));f.flush();H.os.fsync(f.fileno())
    H.dump(W/'SUMMARY.json',result)
    print(json.dumps(result,indent=2),flush=True)

def main():
    p=argparse.ArgumentParser();p.add_argument('--authorize',type=Path);p.add_argument('--plan-only',action='store_true')
    p.add_argument('--quota',type=int,default=25);a=p.parse_args()
    if a.plan_only:
        assert a.authorize is None
        print(json.dumps(dict(status='draft_only_no_formal_data_access',pins=PIN,clean_batch_max=25),indent=2));return
    assert 1<=a.quota<=25
    authority,scope,fresh=approve(a.authorize)
    ref=references(fresh);order=old_rank()
    W.mkdir(exist_ok=True);maint=W/'approval.json'
    if maint.exists():assert H.load(maint)['scope_sha256']==scope
    else:H.dump(maint,dict(scope_sha256=scope,epoch=NOW().isoformat()))
    # Verify the entire original raw cohort once at entry, then each timed input
    # on use. This is after full separate authority and does not run a solver.
    pre=W/'input-preflight.json'
    if pre.exists():
        verify=H.load(pre);assert verify['scope_sha256']==scope and verify['raw_manifest_sha256']==PIN['input_manifest']
    else:
        assert len(list(I.glob('*.txt')))==len(ref)
        for q in ref:checked(I/(q['file']+'.txt'),q['input_sha256'])
        H.dump(pre,dict(scope_sha256=scope,raw_manifest_sha256=PIN['input_manifest'],verified_raw_count=2000))
    out=W/'cases';out.mkdir(exist_ok=True)
    done=sorted(int(c.name) for c in out.iterdir());assert done==list(range(len(done))) and len(done)<=len(ref)
    assert not (W/'SUMMARY.json').exists()
    score=H.imp(H.SCORE,'a23_v3_auth_independent');n=0;wait=0.;begin=time.monotonic();rows=[]
    with H.LOCK.open('rb') as lock:
        f=H.os.fstat(lock.fileno());assert [f.st_dev,f.st_ino]==LOCKID
        for q in ref:
            f=q['file'];x=I/(f+'.txt');c=out/f
            if (c/'result.json').exists():rows.append(verified(c,q,scope));continue
            if NOW()>=CUTOFF or n==a.quota:break
            ready=time.monotonic();fcntl.flock(lock,fcntl.LOCK_EX);wait+=time.monotonic()-ready
            try:
                if NOW()>=CUTOFF:break
                raw=checked(x,q['input_sha256'])
                if c.exists():
                    assert (c/'solver-complete.json').exists(), 'incomplete attempt: preserve and obtain explicit separate recovery permission, do not replay'
                    clk=reading_case(c,q,scope)
                else:
                    c.mkdir(exist_ok=False)
                    H.dump(c/'started.json',dict(case=f,input_sha256=q['input_sha256'],scope_sha256=scope,utc=NOW().isoformat()))
                    clk=H.run_solver([str(EXE)],x,c);H.dump(c/'solver-complete.json',clk)
                assert clk['rc']==0 and not clk['timed_kill'] and clk['wall_ms']<1900 and clk['rss_kib']<1048576
                tape=checked(c/'out.txt',clk['out_sha256']);r,days,p,k=score.replay(raw,tape)
                official=subprocess.run([H.VIS.resolve(),x.resolve(),(c/'out.txt').resolve()],cwd=c,capture_output=True,check=True,timeout=7)
                assert not official.stderr and official.stdout==f'Score = {r}\n'.encode() and r==25*days
                if (c/'judge.txt').exists():assert (c/'judge.txt').read_bytes()==official.stdout
                else:(c/'judge.txt').write_bytes(official.stdout)
                row=dict(**q,**clk,scope_sha256=scope,official=r,independent=r,credited_days=days,early=p,placed=k)
                H.dump(c/'result.json',row);rows.append(row);n+=1
            finally:fcntl.flock(lock,fcntl.LOCK_UN)
            time.sleep(.06)
    if len(rows)==2000:aggregate(order,rows,scope)
    else:print(json.dumps(dict(status='clean_boundary_partial_no_scores',settled=len(rows),new=n,wait_seconds=round(wait,4),elapsed_seconds=round(time.monotonic()-begin,4))),flush=True)
if __name__=='__main__':main()
