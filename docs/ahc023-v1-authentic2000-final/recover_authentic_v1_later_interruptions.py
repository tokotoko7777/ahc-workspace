"""Root allowed at most two further blank, executor-interrupted recovery records."""
from datetime import datetime,timezone
import argparse,fcntl,hashlib,json,os,time
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--case-index',type=int,required=True)
p.add_argument('--ordinal',type=int,required=True)
p.add_argument('--prior-log',type=Path,required=True)
p.add_argument('--root-approved-blank-interruption',action='store_true')
a=p.parse_args()
assert a.root_approved_blank_interruption and a.ordinal in (2,3)
base=Path('run/v1-authentic2000')
original_plan=Path('stage/ahc023-authentic2000-v1-plan')
batch_plan=Path('stage/ahc023-authentic2000-v1-batch-protocol')
ledger=base/'interruption-recovery'
where=ledger/f'attempt-{a.ordinal:02}-case-{a.case_index:04d}'
sha=lambda q:hashlib.sha256(q.read_bytes()).hexdigest()
load=lambda q:json.loads(q.read_text())
assert not where.exists() and not (base/'SUMMARY.json').exists() and not (base/'all-rows.json.gz').exists()
first=ledger/'RECOVERY.json'
assert sha(first)=='351ec30eeb7c26e6a77be12caebbe5ec688e1be9f3ab9938bdfe859daa99f877'
previous=sorted(ledger.glob('attempt-*/RECOVERY.json'))
assert len(previous)==a.ordinal-2
assert a.case_index>int(load(previous[-1] if previous else first)['interrupted'])
pins=load(original_plan/'PLAN_PINS.json')
assert sha(original_plan/'PLAN_PINS.json')==sha(batch_plan/'PLAN_PINS.json')
batch=load(batch_plan/'BATCH_PROTOCOL.json')
for f,h in [(original_plan/'formal_v1.py',batch['both_runner_hashes']['original']),
            (batch_plan/'formal_v1_chunked.py',batch['both_runner_hashes']['bounded']),
            (Path('pub/candidate_reroute_v1.cpp'),pins['candidate_source_sha256']),
            (Path('run/candidate-reroute-v1'),pins['candidate_binary_sha256']),
            (Path('run/native/exact-target/release/gen'),pins['generator_sha256']),
            (Path('run/native/exact-target/release/vis'),pins['visualizer_sha256']),
            (Path('src/replay.py'),pins['python_replay_sha256'])]:
    assert sha(f)==h,f
auth=sha(Path('run/auth-v1-parent-approval.json'))
assert auth==load(base/'approval.json')['approval_sha256']
inputs=load(base/'inputs.json')
assert inputs['seed_sha']==pins['seed_file'][1] and len(inputs['raw_hashes'])==2000
assert sha(Path('run/auth-v1-official-metadata/seeds.txt'))==inputs['seed_sha']
assert os.sched_getaffinity(0)=={8}
assert a.prior_log.is_file() and a.prior_log.name.startswith('auth-v1-compute-') and a.prior_log.parent==Path('run')
assert not any(x in a.prior_log.read_bytes() for x in [b'Traceback',b'AssertionError',b'cutoff partial',b'clean_batch_complete'])
all_cases=sorted((base/'cases').iterdir())
assert [c.name for c in all_cases]==[f'{i:04d}' for i in range(a.case_index+1)]
cold=all_cases[-1]
with Path('../ahc-research-recovery-20261217/benchmark.lock').open('rb') as handle:
    st=os.fstat(handle.fileno())
    assert [st.st_dev,st.st_ino]==pins['lock_device_inode']==[65040,1222241]
    fcntl.flock(handle,fcntl.LOCK_EX|fcntl.LOCK_NB)
    try:
        alive=[]
        for f in Path('/proc').glob('[0-9]*/cmdline'):
            try:argv=f.read_bytes().split(b'\0')
            except (FileNotFoundError,PermissionError,ProcessLookupError):continue
            if any(t.rsplit(b'/',1)[-1] in (b'formal_v1.py',b'formal_v1_chunked.py',b'candidate-reroute-v1') for t in argv):
                alive.append(f.parent.name)
        assert not alive,('formal runner/solver still active',alive)
        for i,c in enumerate(all_cases[:-1]):
            q=load(c/'result.json');r=load(c/'solver-complete.json')
            assert q['valid'] and q['file']==c.name and q['input_sha256']==inputs['raw_hashes'][i]
            assert q['input_sha256']==sha(base/'in'/(c.name+'.txt'))
            assert all(q[k]==r[k] for k in ('rc','timed_kill','wall_ms','cpu_ms','peak_rss_kib','output_sha256','stderr_sha256'))
            assert r['rc']==0 and not r['timed_kill'] and r['wall_ms']<2000 and r['peak_rss_kib']<1048576
            assert r['output_sha256']==sha(c/'out.txt') and r['stderr_sha256']==sha(c/'stderr.txt')
        assert {x.name for x in cold.iterdir()}=={'started.json','out.txt','stderr.txt'}
        started=load(cold/'started.json')
        assert started['file']==f'{a.case_index:04d}' and started['approval']==auth
        assert started['input_sha256']==inputs['raw_hashes'][a.case_index]==sha(base/'in'/(cold.name+'.txt'))
        files={x.name:dict(bytes=x.stat().st_size,sha256=sha(x)) for x in cold.iterdir()}
        assert not files['out.txt']['bytes'] and not files['stderr.txt']['bytes']
        assert time.time()-max(p.stat().st_mtime for p in cold.iterdir())>=8
        where.mkdir(exist_ok=False)
        record=dict(interrupted=cold.name,original_started_utc=started['utc'],ordinal=a.ordinal,
            reason='visible executor runtime disconnected; sole partial operation has empty outputs and no exit/timing/score evidence',
            already_complete_untouched=a.case_index,raw_stdout_stderr_and_clock_verified=a.case_index,
            interrupted_case_has_measured_result=False,interrupted_case_has_output=False,
            input_sha256=started['input_sha256'],approval_sha256=auth,
            candidate_source_sha256=pins['candidate_source_sha256'],candidate_binary_sha256=pins['candidate_binary_sha256'],
            original_runner_sha256=batch['both_runner_hashes']['original'],bounded_runner_sha256=batch['both_runner_hashes']['bounded'],
            prior_clock_log=a.prior_log.name,prior_clock_log_sha256=sha(a.prior_log),
            no_live_formal_process_confirmed=True,exclusive_lock=[st.st_dev,st.st_ino],cpu=8,
            quarantine_files=files,recorded_utc=datetime.now(timezone.utc).isoformat(),
            recovery_scope='one same-seed rerun because no outcome/timing; only unique receipt contributes; total incident retries cap 3')
        q=where/'RECOVERY.json'
        with q.open('x') as f:
            json.dump(record,f,sort_keys=True,indent=2);f.write('\n');f.flush();os.fsync(f.fileno())
        os.rename(cold,where/'original-attempt')
        assert not cold.exists()
        for k,v in files.items():
            assert v['sha256']==sha(where/'original-attempt'/k)
        print('Record:',q,'SHA256:',sha(q),'completed:',a.case_index,'same-CPU 8, original receipts preserved',flush=True)
    finally:fcntl.flock(handle,fcntl.LOCK_UN)
