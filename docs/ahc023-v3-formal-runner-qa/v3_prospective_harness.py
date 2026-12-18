"""Official-score rehearsal for the one predeclared separate V3 cohort.
Plan-only/dry-test, or an authorized issue, bounded batch and aggregate.
"""
from pathlib import Path
from datetime import datetime,timezone
import argparse,csv,fcntl,gzip,hashlib,importlib.util,json,os,re,resource,signal,statistics,subprocess,time
W=Path('run/fresh64-v3')
DESIGN=Path('stage/ahc023-v3-prospective-design')
AUDIT=Path('stage/ahc023-exclusion-recovery-20261218')
ARCHIVE=Path('stage/ahc023-composed-v3-archive40-dev2-final')
LEGACY=Path('stage/ahc023-prospective-gate-plan')
NAMED=Path('run/fresh64-v1/manifest.json')
AUTHENTIC=Path('run/v1-authentic2000/inputs.json')
META=Path('run/auth-v1-official-metadata/seeds.txt')
LOCK=Path('../ahc-research-recovery-20261217/benchmark.lock')
GEN=Path('run/native/exact-target/release/gen')
VIS=Path('run/native/exact-target/release/vis')
SCORE=Path('src/replay.py')
CANON=LEGACY/'canonical_display.py'
NAMES=['v3','v1','old_exact_cell','old_connected','old_v3_shadow']
DOMAIN='2026-12-18/AHC023/composed-v3/isolated-64'
def sha(b):return hashlib.sha256(b).hexdigest()
def shaf(p):return sha(p.read_bytes())
def load(p):return json.loads(p.read_text())
def dump(p,data):
    t=p.with_name(p.name+'.tmp')
    with t.open('x') as h:
        json.dump(data,h,indent=2,sort_keys=True);h.write('\n');h.flush();os.fsync(h.fileno())
    os.replace(t,p)
def imp(p,n):
    s=importlib.util.spec_from_file_location(n,p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
def lines(p):return set(map(int,p.read_text().split()))
def digests(p):
    for line in (p/'SHA256SUMS').read_text().splitlines():
        a,b=line.split('  ',1); assert shaf(p/b)==a,(p,b)
    return shaf(p/'SHA256SUMS')
def cpu_pin():
    rows=[]
    for cpu in Path('/proc/cpuinfo').read_text().strip().split('\n\n'):
        row={k.strip():v.strip() for k,v in [l.split(':',1) for l in cpu.splitlines() if ':' in l]}
        if row.get('processor')=='8':
            rows.append({k:row[k] for k in ('vendor_id','cpu family','model','model name','stepping','flags')})
    assert len(rows)==1
    return sha(json.dumps(dict(arch=os.uname().machine,logical_cpu_8=rows[0]),sort_keys=True).encode())
def settings(auth,phase):
    assert auth is not None,'explicit separate one-V3 prospective authority required'
    assert os.sched_getaffinity(0)=={8}
    z=load(auth);p=load(DESIGN/'PROPOSED_PINS.json')
    assert z['explicit_parent_approval_one_v3_64'] is True and z['state']=='v3_prospective_64_only'
    assert z['domain']==DOMAIN and z['explicit_no_authentic_run'] is True
    assert z['candidate_sha256']==p['candidate_arms']['v3']['source_sha256']
    assert z['design_manifest_sha256']==digests(DESIGN)
    assert z['fixed_archived_gate_sha256']==p['archive40_evidence_manifest']==digests(ARCHIVE)
    assert z['this_runner_sha256']==shaf(Path(__file__)) and z['cpu8_identity_sha256']==cpu_pin()
    assert re.fullmatch('[0-9a-f]{40}',z['verified_design_git_commit'])
    assert re.fullmatch('[0-9a-f]{40}',z['verified_archive_git_commit'])
    for k in NAMES:
        arm=p['candidate_arms'][k]
        assert shaf(Path(arm['argv'][0]))==arm['binary_sha256']
        assert shaf(Path(arm['source_path']))==arm['source_sha256']
    for key,f in [('gen_sha256',GEN),('vis_sha256',VIS),('independent_replay_sha256',SCORE),
                  ('canonical_display_sha256',CANON),('fresh64_input_metadata_sha256',NAMED),
                  ('official_ordered_seeds_sha256',META),('official_input_hash_manifest_sha256',AUTHENTIC)]:
        assert shaf(f)==p[key]
    st=LOCK.stat()
    assert [st.st_dev,st.st_ino]==p['lock_device_inode']==[65040,1222241]
    assert p['gate_population']==64 and p['d_groups']=={str(k):16 for k in range(1,5)}
    assert p['thresholds']['min_wins_case_max']==42 and p['thresholds']['candidate_total_gain_over_case_max_at_least_per_mille']==4
    assert p['thresholds']['hard_wall_ms_exclusive']==2000 and p['thresholds']['ready_wall_ms_exclusive']==1900
    assert p['thresholds']['cpu_memory_kib_exclusive']==1048576 and p['thresholds']['worst_loss_at_most_percent_of_case_max']==1
    assert all(p['thresholds'][k] for k in ('no_negative_d_total','positive_excluding_largest_single_win','official_and_independent_legal_for_all_arms'))
    if phase in ('issue','batch'):
        cutoff=datetime.fromisoformat(z['cutoff_utc']);assert cutoff.tzinfo is not None and datetime.now(timezone.utc)<cutoff
    return p,z
def exclusions(p):
    assert digests(AUDIT)==p['raw_exclusion_manifest']
    with gzip.open(AUDIT/'conservative-numeric-4976.txt.gz','rt') as h:old=set(map(int,h.read().split()))
    raw=set();norm=set()
    for n in ['raw-original-proofs-3962.csv.gz','deterministic-existing-hashes.csv.gz','joint-original-hashes.csv','official-bundled-exclusion.csv']:
        f=AUDIT/n
        with (gzip.open(f,'rt') if f.suffix=='.gz' else f.open()) as h:
            for v in csv.DictReader(h):
                assert int(v['seed']) in old
                raw.add(v['raw_sha256'])
                if v.get('whitespace_normalized_sha256'):norm.add(v['whitespace_normalized_sha256'])
    a=load(NAMED);fids={int(v['seed']) for v in a};fr={v['input_sha'] for v in a};fn={v['normalized_sha256'] for v in a}
    ids=lines(META);official_raw=set(load(AUTHENTIC)['raw_hashes'])
    assert (len(a),len(fids),len(fr),len(fn),len(ids),len(official_raw))==(64,64,64,64,2000,2000)
    assert (len(old),len(raw),len(norm))==(4976,4808,1244)
    assert ids<=old and official_raw<=raw and not(old&fids or raw&fr or norm&fn)
    excluded=(old|fids|ids,raw|fr|official_raw,norm|fn)
    assert tuple(map(len,excluded))==(5040,4872,1308)
    return excluded
def issue(auth):
    p,z=settings(auth,'issue')
    banned,raw,norm=exclusions(p)
    W.mkdir(exist_ok=False)
    # This latch is written before any candidate number is calculated.
    permit=dict(scope_sha256=shaf(auth),design=z['design_manifest_sha256'],domain=DOMAIN,state='seed_formula_started_once')
    dump(W/'issuance.json',permit)
    ids=[]
    for index in range(16):
        for d in range(1,5):
            atom=f'{DOMAIN}/{d}/{index}'.encode('ascii')
            seed=(int.from_bytes(hashlib.sha256(atom).digest()[:8],'big')&~3)|(d-1)
            ids.append(seed)
    seedfile=W/'seeds.txt'
    with seedfile.open('x') as h:
        for seed in ids:print(seed,file=h)
    permit['seed_sha256']=shaf(seedfile)
    assert len(ids)==len(set(ids))==64 and not(banned&set(ids)), 'stop: numeric overlap; never reseed'
    g=subprocess.run([GEN.resolve(),'--dir',W/'in',seedfile],capture_output=True,timeout=60)
    if g.returncode:
        (W/'gen_error.txt').write_bytes(g.stderr)
        raise SystemExit('Pinned native generation failed; no repetition allowed')
    c=imp(CANON,'canonical_fresh_v3')
    cohort=[];known_raw=set();known_norm=set();bad=[]
    assert len(list((W/'in').glob('*.txt')))==64
    for i,seed in enumerate(ids):
        f=f'{i:04d}';b=(W/'in'/(f+'.txt')).read_bytes()
        rh=sha(b);nh=sha(c.normalize(b))
        if c.canonical(b)!=b or rh in raw|known_raw or nh in norm|known_norm:bad.append(f)
        known_raw.add(rh);known_norm.add(nh)
        cohort.append(dict(file=f,seed=seed,d=seed%4+1,input_sha256=rh,normalized_sha256=nh))
    dump(W/'manifest.json',cohort)
    permit.update(state='blocked' if bad else 'sealed_ready',fail_case_names=bad,cohort_sha256=shaf(W/'manifest.json'))
    dump(W/'issuance.json',permit)
    assert not bad,'stop: duplicate/noncanonical; never replace a case'
    print(json.dumps(dict(state='sealed_ready',candidate_cases=64,cohort_sha256=permit['cohort_sha256'])),flush=True)
def run_solver(argv,x,folder):
    with x.open('rb') as fd,(folder/'out.txt').open('xb') as out,(folder/'stderr.txt').open('xb') as err:
        start=time.perf_counter_ns()
        pid=os.fork()
        if not pid:
            try:
                os.dup2(fd.fileno(),0);os.dup2(out.fileno(),1);os.dup2(err.fileno(),2)
                resource.setrlimit(resource.RLIMIT_AS,(1024**3,1024**3))
                resource.setrlimit(resource.RLIMIT_FSIZE,(32*1024**2,32*1024**2))
                exe=str(Path(argv[0]).resolve());os.execv(exe,[exe,*argv[1:]])
            except BaseException:os._exit(127)
        kill=False
        while True:
            x,status,r=os.wait4(pid,os.WNOHANG)
            if x:break
            if time.perf_counter_ns()-start>=2_000_000_000:
                try:os.kill(pid,signal.SIGKILL)
                except ProcessLookupError:pass
                x,status,r=os.wait4(pid,0);kill=True;break
            time.sleep(.001)
    return dict(rc=os.waitstatus_to_exitcode(status),timed_kill=kill,
                wall_ms=round((time.perf_counter_ns()-start)/1e6,4),cpu_ms=round((r.ru_utime+r.ru_stime)*1000,4),
                rss_kib=r.ru_maxrss,out_sha256=shaf(folder/'out.txt'),stderr_sha256=shaf(folder/'stderr.txt'))
def context(auth,phase):
    p,z=settings(auth,phase);r=load(W/'issuance.json')
    assert r['state']=='sealed_ready' and r['scope_sha256']==shaf(auth)
    assert r['cohort_sha256']==shaf(W/'manifest.json') and shaf(W/'seeds.txt')==r['seed_sha256']
    cohort=load(W/'manifest.json')
    assert len(cohort)==64
    return p,z,cohort
def verify_completed(f,m):
    r=load(f/'case.json')
    assert all(r[k]==v for k,v in m.items()) and set(r['roles'])==set(NAMES)
    for k,q in r['roles'].items():
        files=f/k
        assert load(files/'legal.json')==q
        clock=load(files/'clock.json')
        assert all(q.get(key)==v for key,v in clock.items())
        assert q['official']==q['independent']==q['area']*25
        assert q['wall_ms']<1900 and q['rc']==0 and not q['timed_kill'] and q['rss_kib']<1048576
        assert q['out_sha256']==shaf(files/'out.txt') and q['stderr_sha256']==shaf(files/'stderr.txt')
    return r
def batch(auth,quota):
    assert 1<=quota<=4
    p,z,cohort=context(auth,'batch')
    scores=imp(SCORE,'fresh_v3_independent_score')
    cutoff=datetime.fromisoformat(z['cutoff_utc'])
    cases=W/'cases';cases.mkdir(exist_ok=True)
    indices=sorted(int(v.name) for v in cases.iterdir())
    assert indices==list(range(len(indices))) and len(indices)<=len(cohort)
    completed=0
    with LOCK.open('rb') as lock:
        q=os.fstat(lock.fileno());assert [q.st_dev,q.st_ino]==p['lock_device_inode']
        for idx,m in enumerate(cohort):
            assert m['file']==f'{idx:04d}' and int(m['d'])==m['seed']%4+1
            f=cases/m['file']
            if (f/'case.json').exists():
                verify_completed(f,m)
                continue
            assert not f.exists(),'partial case or unsafe arm: freeze this one-use trial, do not replay'
            if datetime.now(timezone.utc)>=cutoff:break
            fcntl.flock(lock,fcntl.LOCK_EX)
            try:
                if datetime.now(timezone.utc)>=cutoff:break
                x=W/'in'/(m['file']+'.txt');b=x.read_bytes();assert sha(b)==m['input_sha256']
                f.mkdir(exist_ok=False)
                names=NAMES[idx%5:]+NAMES[:idx%5]
                dump(f/'STARTED.json',dict(seed=m['seed'],case=m['file'],order=names))
                rows={}
                for k in names:
                    q=f/k;q.mkdir(exist_ok=False)
                    got=run_solver(p['candidate_arms'][k]['argv'],x,q)
                    dump(q/'clock.json',got)
                    assert not got['timed_kill'] and got['rc']==0 and got['wall_ms']<1900 and got['rss_kib']<1048576
                    native=subprocess.run([VIS.resolve(),x.resolve(),(q/'out.txt').resolve()],
                       cwd=q,capture_output=True,check=True,timeout=7)
                    assert not native.stderr
                    s,n,early,placed=scores.replay(b,(q/'out.txt').read_bytes())
                    assert native.stdout==f'Score = {s}\n'.encode() and s==25*n
                    r=dict(**got,official=s,independent=s,area=n)
                    dump(q/'legal.json',r);rows[k]=r
                dump(f/'case.json',dict(**m,roles=rows))
            finally:fcntl.flock(lock,fcntl.LOCK_UN)
            completed+=1
            if completed==quota:break
    print(json.dumps(dict(completed_cases=sum(1 for _ in cases.glob('*/case.json')),newly_saved=completed)),flush=True)
def numeric(rows):
    assert len(rows)==64
    scores=[x['roles']['v3']['official'] for x in rows]
    v1s=[x['roles']['v1']['official'] for x in rows]
    envelope=[max(x['roles'][k]['official'] for k in NAMES if k!='v3') for x in rows]
    change=[a-b for a,b in zip(scores,envelope)]
    d={k:sum(y for r,y in zip(rows,change) if r['d']==k) for k in range(1,5)}
    assert [sum(r['d']==k for r in rows) for k in range(1,5)]==[16]*4
    criteria=dict(envelope_relative=1000*sum(change)>=4*sum(envelope),wins=sum(x>0 for x in change)>=42,
                  worst_relative=all(100*x>=-y for x,y in zip(change,envelope)),
                  positive_without_best=sum(change)-max(change)>0,d_group=all(x>=0 for x in d.values()))
    return dict(candidate=sum(scores),v1=sum(v1s),envelope=sum(envelope),gain=sum(change),gain_over_v1=sum(scores)-sum(v1s),
                wins=sum(x>0 for x in change),ties=sum(x==0 for x in change),losses=sum(x<0 for x in change),
                worst=min(change),without_best=sum(change)-max(change),d=d,criteria=criteria)
def aggregate(auth):
    _,_,cohort=context(auth,'aggregate')
    cases=W/'cases'
    assert len(list(cases.glob('*/case.json')))==64
    rows=[]
    for m in cohort:
        rows.append(verify_completed(cases/m['file'],m))
    result=numeric(rows)
    result['timing']={k:dict(max_wall_ms=max(a['roles'][k]['wall_ms'] for a in rows),
        median_wall_ms=statistics.median(a['roles'][k]['wall_ms'] for a in rows),
        max_rss_kib=max(a['roles'][k]['rss_kib'] for a in rows)) for k in NAMES}
    result['status']='prospective_gate_passed' if all(result['criteria'].values()) else 'prospective_gate_failed'
    result['protected_formal_opened']=False
    assert not (W/'SUMMARY.json').exists()
    dump(W/'SUMMARY.json',result)
    print(json.dumps(result,indent=2))
def main():
    p=argparse.ArgumentParser()
    p.add_argument('phase',nargs='?',choices=['dry','issue','batch','aggregate'],default='dry')
    p.add_argument('--authorize',type=Path);p.add_argument('--quota',type=int,default=4)
    a=p.parse_args()
    if a.phase=='dry':
        z=[dict(d=k,roles={n:dict(official=840000 if n=='v3' else 820000) for n in NAMES}) for k in range(1,5) for d in range(16)]
        assert all(numeric(z)['criteria'].values())
        z[0]['roles']['v3']['official']=809000
        assert not numeric(z)['criteria']['worst_relative']
        print('Dry synthetic arithmetic only. No computed seed numbers, no generator/solver, no protected inputs.')
    elif a.phase=='issue':issue(a.authorize)
    elif a.phase=='batch':batch(a.authorize,a.quota)
    else:aggregate(a.authorize)
if __name__=='__main__':main()
