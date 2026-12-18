#!/usr/bin/env python3
"""No official case maps/scores, no official solver; toy tapes, real dual scoring."""
from pathlib import Path
from tempfile import TemporaryDirectory
from datetime import datetime,timedelta,timezone
import contextlib,io,json,sys
import v3_authentic_replay as M
H=M.H

def call(args):
    old=sys.argv;sys.argv=['v3_authentic_replay.py',*args]
    try:
        o=io.StringIO()
        with contextlib.redirect_stdout(o):M.main()
        return json.loads(o.getvalue())
    finally:sys.argv=old

def blocked(fn,why=None):
    try:fn()
    except AssertionError as e:
        if why:assert why in str(e),e
        return
    raise AssertionError('unsafe test path did not block')

def check_gate_test():
    empty=dict(max_wall_ms=1712,median_wall_ms=1701,max_rss_kib=7000)
    matches=[dict(file=f'{i:04d}',seed=40000+i,d=i%4+1,input_sha256=str(i),normalized_sha256=str(i+64)) for i in range(64)]
    summary=dict(status='prospective_gate_passed',protected_formal_opened=False,criteria={k:True for k in M.CRITERIA},
        timing={k:empty for k in H.NAMES},wins=60,ties=4,losses=0)
    seal=dict(cohort_sha256='toy');packed=dict(arm_roles=dict.fromkeys(H.NAMES),criteria=summary['criteria'],cohort_hash='toy',formal_v3_inputs_opened=False)
    M.check_gate(summary,seal,matches,packed)
    blocked(lambda:M.check_gate(dict(summary,criteria=dict.fromkeys('abcde',True)),seal,matches,packed))
    blocked(lambda:M.check_gate(dict(summary,timing=dict(v3=empty)),seal,matches,packed))
    blocked(lambda:M.check_gate(summary,seal,matches,dict(packed,arm_roles=dict(v3=None))))
    blocked(lambda:M.check_gate(summary,seal,matches[:-1]+[matches[0]],packed))

def make_raw(s):
    # Original geometry size, but artificially constructed completely open
    # graph, a single two-day crop, guaranteed not the frozen generated data.
    return ('100 20 20 0\n'+'0'*20+'\n') .encode()+(''.join('0'*20+'\n' for _ in range(18))+
        ''.join('0'*19+'\n' for _ in range(20))+f'1\n{s} {s+1}\n').encode()

def main():
    check_gate_test()
    # Prove opening is unreachable with no valid approval. Displace entry
    # points for metadata and historic scores with traps, not fake files.
    def bad(*a,**k):raise AssertionError('unexpected protected read')
    old=(M.references,M.old_rank);M.references=M.old_rank=bad
    assert call(['--plan-only'])['status']=='draft_only_no_formal_data_access'
    blocked(lambda:call([]),'separate explicit formal approval required')
    blocked(lambda:call(['--quota','26']))
    M.references,M.old_rank=old
    checked_vis=M.checked(H.VIS,M.PIN['official_vis']);assert checked_vis
    with TemporaryDirectory(prefix='v3-authority-synthetic-only-',dir='run') as tmp:
        p=Path(tmp);M.I=p/'in';M.I.mkdir();H.LOCK=p/'lock';H.LOCK.touch();st=H.LOCK.stat();M.LOCKID=[st.st_dev,st.st_ino]
        ref=[]
        for i in range(26):
            raw=make_raw(i+1);name=f'{i:04d}';(M.I/(name+'.txt')).write_bytes(raw)
            ref.append(dict(file=name,seed=500+i,d=i%4+1,input_sha256=H.sha(raw),previous_v1=50,original_candidate=50))
        scope='synthetic-only'
        M.references=lambda *args:ref
        M.old_rank=lambda: [(1782120500,'synthetic')]
        M.approve=lambda *args:({},scope,[])
        M.time.sleep=lambda *_:None
        count=[0]
        actual_tape=b'1\n1 0 1 1\n'
        def temp_solver(argv,inp,c):
            count[0]+=1
            (c/'out.txt').write_bytes(actual_tape);(c/'stderr.txt').write_bytes(b'')
            return dict(rc=0,timed_kill=False,wall_ms=1.0,cpu_ms=0.01,rss_kib=1000,
                        out_sha256=H.sha(actual_tape),stderr_sha256=H.sha(b''))
        H.run_solver=temp_solver
        base=datetime(2026,1,1,tzinfo=timezone.utc);M.CUTOFF=base
        M.NOW=lambda:base-timedelta(seconds=1)
        M.W=p/'normal';one=call(['--quota','25']);assert one['settled']==one['new']==count[0]==25
        two=call(['--quota','25']);assert two['settled']==26 and two['new']==1 and count[0]==26
        for f in (M.W/'cases').glob('*/result.json'):
            r=H.load(f);assert r['official']==r['independent']==50
        def attempted(path,ready):
            c=path/'cases'/'0000';c.mkdir(parents=True)
            H.dump(c/'started.json',dict(case='0000',scope_sha256=scope,input_sha256=ref[0]['input_sha256']))
            if ready:H.dump(c/'solver-complete.json',temp_solver([],None,c))
            return c
        M.W=p/'interrupted';c=attempted(M.W,False);before=count[0]
        blocked(lambda:call(['--quota','1']),'incomplete attempt: preserve')
        assert c.is_dir() and not (c/'solver-complete.json').exists() and count[0]==before
        M.W=p/'score-only';c=attempted(M.W,True);before=count[0]
        resumed=call(['--quota','1']);assert resumed['settled']==resumed['new']==1 and count[0]==before
        assert H.load(c/'result.json')['official']==50
        M.W=p/'cutoff-before';M.NOW=lambda:base
        cut=call(['--quota','25']);assert cut['settled']==0 and count[0]==before
        M.W=p/'cutoff-while-lock';stamps=iter([base-timedelta(seconds=1)]*2+[base]);M.NOW=lambda:next(stamps)
        cut=call(['--quota','25']);assert cut['settled']==0 and count[0]==before
    print(json.dumps(dict(unauthorized_protected_reads=0,gate_schema_negative_checks=4,legal_artificial_native_and_independent=27,
        first_clean_quota=25,second_clean_quota=1,completed_solver_replay_forbidden=True,partial_attempt_replay_forbidden=True,
        cutoff_before_and_after_lock=True,formal_case_bodies_read=0),indent=2))
if __name__=='__main__':main()
