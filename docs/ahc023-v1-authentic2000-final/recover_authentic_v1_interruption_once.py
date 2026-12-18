"""One explicitly authorized environment-interruption recovery, not score-dependent."""
from datetime import datetime,timezone
import fcntl,hashlib,json,os,sys
from pathlib import Path
assert sys.argv[1:]==['--root-approved-one-interruption-1726']
w=Path('run/v1-authentic2000')
plan=Path('stage/ahc023-authentic2000-v1-plan')
lock=Path('../ahc-research-recovery-20261217/benchmark.lock')
p=json.loads((plan/'PLAN_PINS.json').read_text())
expected_n=1726
original=w/'cases'/f'{expected_n:04d}'
quarantine=w/'interruption-recovery'
sha=lambda path:hashlib.sha256(path.read_bytes()).hexdigest()
assert not quarantine.exists() and not (w/'SUMMARY.json').exists() and not (w/'all-rows.json.gz').exists()
assert not Path('run/auth-v1-compute-resume.log').exists()
for name,k in [('pub/candidate_reroute_v1.cpp','candidate_source'),('run/candidate-reroute-v1','candidate_binary')]:
    assert sha(Path(name))==p[k+'_sha256']
auth=sha(Path('run/auth-v1-parent-approval.json'))
assert json.loads((w/'approval.json').read_text())['approval_sha256']==auth
m=json.loads((w/'inputs.json').read_text())
assert m['seed_sha']==p['seed_file'][1]
assert sha(w/'in/1726.txt')==m['raw_hashes'][1726]
assert len(m['raw_hashes'])==2000
with lock.open('rb') as h:
    st=os.fstat(h.fileno());assert (st.st_dev,st.st_ino)==(65040,1222241)
    fcntl.flock(h,fcntl.LOCK_EX|fcntl.LOCK_NB)
    try:
        relevant=[]
        for path in Path('/proc').glob('[0-9]*/cmdline'):
            try:args=path.read_bytes().split(b'\0')
            except (PermissionError,FileNotFoundError,ProcessLookupError):continue
            if any(a.rsplit(b'/',1)[-1] in (b'formal_v1.py',b'candidate-reroute-v1') for a in args):
                relevant.append(path.parent.name)
        assert not relevant,('live formal process',relevant)
        expected=[f'{i:04d}' for i in range(expected_n+1)]
        existing=sorted((w/'cases').iterdir())
        assert [c.name for c in existing]==expected
        for i,c in enumerate(existing[:-1]):
            assert (c/'result.json').is_file() and (c/'solver-complete.json').is_file()
            z=json.loads((c/'result.json').read_text()); r=json.loads((c/'solver-complete.json').read_text())
            assert z['valid'] and z['file']==c.name and z['input_sha256']==m['raw_hashes'][i]
            assert all(r[k]==z[k] for k in ('rc','timed_kill','wall_ms','cpu_ms','peak_rss_kib','output_sha256','stderr_sha256'))
            assert r['rc']==0 and not r['timed_kill'] and r['wall_ms']<2000 and r['peak_rss_kib']<1048576
            assert sha(c/'out.txt')==r['output_sha256'] and sha(c/'stderr.txt')==r['stderr_sha256']
        assert {x.name for x in original.iterdir()}=={'started.json','out.txt','stderr.txt'}
        assert (original/'out.txt').stat().st_size==(original/'stderr.txt').stat().st_size==0
        s=json.loads((original/'started.json').read_text())
        assert s['approval']==auth and s['file']=='1726' and s['input_sha256']==m['raw_hashes'][1726]
        assert s['utc']=='2026-12-18T03:55:05.661646+00:00'
        assert sha(plan/'formal_v1.py')=='dc2c85a4c86385692ac1cb017e48c0dddee991495551dad7a24eb361f9a7565b'
        evidence={x.name:{'bytes':x.stat().st_size,'sha256':sha(x)} for x in sorted(original.iterdir())}
        quarantine.mkdir(exist_ok=False)
        record=dict(
            root_scope='one explicit environment interruption recovery in the same environment; no populated receipt, score, seed substitution or repeated measured case',
            interrupted='1726',original_started_utc=s['utc'],reason='executor connection/runtime stopped before the invocation produced stdout, stderr or a wait4 timing receipt',
            interrupted_case_has_measured_result=False,interrupted_case_has_output=False,
            already_complete_untouched=expected_n,hashes_match_completed=expected_n,
            input_sha256=m['raw_hashes'][1726],approval_sha256=auth,
            candidate_source_sha256=p['candidate_source_sha256'],candidate_binary_sha256=p['candidate_binary_sha256'],
            original_runner_sha256=sha(plan/'formal_v1.py'),
            original_clock_log_sha256=sha(Path('run/auth-v1-compute.log')),
            no_live_formal_process_confirmed=True,exclusive_lock=[st.st_dev,st.st_ino],
            quarantine_files=evidence,recorded_utc=datetime.now(timezone.utc).isoformat(),
            recovery='move sole incomplete record out of cases; resume the unchanged, previously authorized command once'
        )
        # The intent survives even if the wrapper is interrupted after mkdir.
        path=quarantine/'RECOVERY.json'
        with path.open('x') as f:
            json.dump(record,f,sort_keys=True,indent=2);f.write('\n');f.flush();os.fsync(f.fileno())
        moved=quarantine/'case-1726-original-attempt'
        os.rename(original,moved)
        assert all(sha(moved/k)==v['sha256'] for k,v in evidence.items())
        assert not original.exists()
        print('Archived original empty interruption; unchanged measured records',expected_n,'recovery SHA256',sha(path),flush=True)
    finally:fcntl.flock(h,fcntl.LOCK_UN)
