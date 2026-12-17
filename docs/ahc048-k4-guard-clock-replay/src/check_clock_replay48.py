#!/usr/bin/env python3
"""The actual binary is unchanged. Give both diagnostic copies the exact same clock reads."""
from pathlib import Path
import hashlib,json,os,sys,subprocess,re
from replay import replay
from render_replay import replay_rgb
out=Path(sys.argv[1]).resolve();out.mkdir();(wd:=out/'visrun').mkdir()
here=Path.cwd();f=here/'run/k4-dual-hold-short/in/0000.txt';raw=f.read_bytes()
base=here/'bin/render_only-clock';dual=here/'bin/k4_dual-clock';vis=here/'official/tools/target/release/vis'
sha=lambda x:hashlib.sha256(x).hexdigest()
orig=here/'run/k4-dual-hold48/raw'
assert os.sched_getaffinity(0)=={6}
def parse(r,k):
    s=r.decode() if isinstance(r,bytes) else r
    u,=[l for l in s.splitlines() if l.startswith(k+' ')]
    z=u.split()[1:];return dict(zip(z[::2],z[1::2],strict=True))
def call(name,argv,opts):
    p=subprocess.run(argv,input=raw,capture_output=True,check=True,env=dict(os.environ,**opts),timeout=15)
    (out/f'{name}.out').write_bytes(p.stdout);(out/f'{name}.err').write_bytes(p.stderr)
    return p
checks=[]
for jobs,orig_mode in [(523,'D'),(546,'A')]:
    params={'AHC_CLOCK_POLICY_CAP':str(jobs)}
    trace=out/f'clock-{jobs}.bin';p=out/f'{jobs}.positive-a.out'
    rec=call(f'{jobs}.positive-a',[base,'render'],dict(params,AHC_CLOCK_RECORD=str(trace)))
    a=call(f'{jobs}.replay-a',[base,'render'],dict(params,AHC_CLOCK_REPLAY=str(trace)))
    d=call(f'{jobs}.replay-d',[dual,'dual-portfolio'],dict(params,AHC_CLOCK_REPLAY=str(trace)))
    oracle_stem=orig/f'k4-dual-hold-short.0000.{orig_mode}'
    previous=parse(Path(str(oracle_stem)+'.err').read_bytes(),'TRACE048')
    ref=Path(str(oracle_stem)+'.out').read_bytes()
    clock=[parse(x.stderr,'CLOCKCHECK') for x in (rec,a,d)]
    solve=[parse(x.stderr,'TRACE048') for x in (rec,a,d)]
    assert len({x['positions'] for x in clock})==1 and len({x['reads'] for x in clock})==1
    assert int(clock[0]['reads'])==int(clock[0]['positions'])==trace.stat().st_size//8
    assert [x['extra'] for x in clock]==['0','0','1'] and [x['anchors'] for x in clock]==['1']*3
    assert rec.stdout==a.stdout==d.stdout and solve[0]==solve[1]==solve[2]
    assert int(solve[0]['completed'])==jobs and solve[0]['stop']=="deadline-interrupted-policy"
    assert int(solve[0]['called'])==jobs+1 and solve[0]['candidate_hash']==previous['candidate_hash']
    n=int(solve[0]['incumbent'])
    j=subprocess.run([vis,f,p],cwd=wd,check=True,capture_output=True,timeout=10)
    (out/f'{jobs}.judge').write_bytes(j.stdout);assert not j.stderr
    score=int(re.fullmatch(rb'Score = (\d+)\s*',j.stdout)[1])
    r,c=replay_rgb(raw,a.stdout)
    assert score==r[0]==replay(raw,a.stdout)[0]==n and len(c)==1000
    m=parse(d.stderr,'K4DUAL')
    assert m['applicable']==m['chosen']==m['build_us']=='0'
    z=dict(jobs=jobs,score=score,previous_score=int(previous['incumbent']),
        score_reproduced=score==int(previous['incumbent']),original_bytes=rec.stdout==ref,
        same_tape_base_and_test=True,matched_read_count=int(clock[0]['reads']),
        input_sha=sha(raw),output_sha=sha(a.stdout),oracle_output_sha=sha(ref),tape_sha=sha(trace.read_bytes()),
        clock=clock,solver=solve[0],reference_solver=previous)
    checks.append(z);print(z,flush=True)
(out/'summary.json').write_text(json.dumps(checks,indent=2)+'\n')
