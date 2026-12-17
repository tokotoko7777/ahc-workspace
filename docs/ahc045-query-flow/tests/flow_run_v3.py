#!/usr/bin/env python3
"""Native official dialogues with rotated arms and replay audit; isolated CPUs per design."""
import argparse,csv,hashlib,gzip,json,os,subprocess,time,re,sys
from pathlib import Path
from flow_audit_v3 import audit
here=Path(__file__).resolve().parent.parent
def sha(b):return hashlib.sha256(b).hexdigest()
def observe(args,env=None):
    tic=time.monotonic();u=subprocess.run(args,input=data,capture_output=True,timeout=2.5,env=env);dt=time.monotonic()-tic
    if u.returncode!=0 or dt>=2.0:
        raise RuntimeError((u.returncode,dt,u.stdout[-600:],u.stderr[-3200:]))
    return u,dt
p=argparse.ArgumentParser()
p.add_argument('study');p.add_argument('split');p.add_argument('arms',nargs='+');p.add_argument('--limit',type=int)
p.add_argument('--shadow',action='store_true')
p.add_argument('--only',nargs='+',type=int)
p.add_argument('--paired',nargs=2)
p.add_argument('--count-to',nargs='+',default=[])
args=p.parse_args()
stop_path=here/'checkpoints'/(args.study+'-deadline.txt')
stop_at=float(stop_path.read_text()) if stop_path.is_file() else None
def check_stop():
    if stop_at is not None and time.time()>=stop_at:
        print(args.study,'stopping at the predeclared development window boundary',flush=True)
        raise SystemExit(86)
check_stop()
root=here/'dev'/args.split
M=json.loads((root/'manifest.json').read_text())['rows']
case=f'{args.study}-{args.split}';qs=here/'raw'/case;qs.mkdir(exist_ok=True,parents=True)
res=here/'results'/(case+'.csv');checker=here/'official/tester'
cmd0=[checker,here/'bin/solver_time']
stamp={a:sha((here/'bin'/a).read_bytes()) for a in args.arms}
stamp.update(files={f:sha((here/f).read_bytes()) for f in ('tests/flow_run_v3.py','tests/flow_audit_v3.py','tests/validate_reuse.py','official/tester','bin/solver_time')},manifest=sha((root/'manifest.json').read_bytes()),
             core=sorted(os.sched_getaffinity(0)),paired=args.paired,shadow=args.shadow,count_to=args.count_to)
j=qs/'run.json'
if j.is_file():assert json.loads(j.read_text())==stamp
else:j.write_text(json.dumps(stamp,indent=1)+'\n')
prev={(r['file'],r['arm']):r for r in csv.DictReader(res.open())} if res.is_file() else {}
with res.open('a') as f:
    w=None
    for ind,r in enumerate(M[:args.limit]):
        check_stop()
        if args.only and ind not in args.only:continue
        i=r['file'];data=(root/'in'/f'{i}.txt').read_bytes();assert r['sha256']==sha(data)
        k=(ind//2)%len(args.arms);o=(args.arms[k:]+args.arms[:k])[::1 if ind%2==0 else -1]
        if args.count_to:
            first,*rest=args.count_to
            o.remove(first);o.insert(0,first)
        if args.paired:
            act,sh=args.paired
            if o.index(sh)<o.index(act):
                a,b=o.index(sh),o.index(act);o[a],o[b]=o[b],o[a]
        block={}
        for arm in o:
            if (i,arm) in prev:
                block[arm]=prev[(i,arm)]
                assert block[arm]['input_sha']==r['sha256']
                continue
            env=None
            if args.paired and arm==sh:
                env=os.environ.copy();env['QFLOW_MATCH_LENGTH']=str(block[act]['early'])
            if args.count_to and arm in args.count_to[1:]:
                env=os.environ.copy();env['QFLOW_MATCH_LENGTH']=str(block[args.count_to[0]]['early'])
            u,dt=observe(cmd0+[here/'bin'/arm],env)
            for fmt,b in [('out',u.stdout),('log',u.stderr)]:
                (qs/(i+'-'+arm+'.'+fmt+'.gz')).write_bytes(gzip.compress(b,compresslevel=3,mtime=0))
            try:q,shadow=audit(data,u.stdout,u.stderr)
            except Exception:
                print('AUDIT ERROR:',case,i,arm,flush=True);raise
            if args.shadow and (q["tree_q"]>0 or q["core_q"]>0 or q["core_changes"]>0):
                # Same full prefix in both outcomes. Unlike timed A/B, no
                # earlier timer/different comparison count can affect this difference.
                plan=qs/(i+'-'+arm+'.shadow')
                plan.write_bytes(shadow)
                z,dt0=observe([checker,sys.executable,here/'tests/replay_case.py',plan])
                assert re.findall(rb'^Score = (\d+)$',z.stderr,re.M)==[str(q['shadow_score']).encode()]
                assert sha(z.stdout)==q['shadow_hash']
                plan.unlink()
                (qs/(i+'-'+arm+'.shadow.gz')).write_bytes(gzip.compress(shadow,compresslevel=3,mtime=0))
            if not w:
                w=csv.DictWriter(f,fieldnames=['arm','file','seed','m','l','w','input_sha','wall',*q]);assert not prev or set(next(iter(prev.values())))==set(w.fieldnames)
                if not prev:w.writeheader()
            v=dict(arm=arm,file=i,seed=r['seed'],m=r['M'],l=r['L'],w=r['W'],input_sha=r['sha256'],wall=f'{dt:.7f}',**q)
            w.writerow(v);f.flush();block[arm]=v
        if args.paired:
            assert [str(block[act][k]) for k in ['early','early_hash']]==[str(block[sh][k]) for k in ['early','early_hash']]
        print(case,i,' '.join(f"{a}:{d['score']}/{d['queries']}/{d['early']}/{d['tree_gain']}/{d['near_gain']}" for a,d in block.items()),flush=True)
