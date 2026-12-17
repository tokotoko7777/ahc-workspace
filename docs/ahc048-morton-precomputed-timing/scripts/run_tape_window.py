#!/usr/bin/env python3
"""Later-only Linux runner. An ordinary invocation checks the frozen plan, never runs timings."""
import argparse
import fcntl
import json
import os
from pathlib import Path
import platform
import select
import signal
import stat
import subprocess
import sys
import time

import tape_common as c

ENV = {'LC_ALL':'C','LANG':'C','TZ':'UTC','PATH':'/usr/bin:/bin'}
SCOPE = 'AHC048 six artificial precomputed tape-live only; not contest time or adoption'
FUTURE = 'explicit authorization needed for each separate build/query lock window'
stop_signal=0

def stamp():
    return {'unix_ns':time.time_ns(),'mono_ns':time.monotonic_ns()}
def json_new(path,data):
    with path.open('x',encoding='utf8',newline='\n') as f:
        json.dump(data,f,sort_keys=True,indent=2)
        f.write('\n')
        f.flush()
        os.fsync(f.fileno())
def append(path,row):
    with path.open('a',encoding='utf8',newline='\n') as f:
        f.write(json.dumps(row,sort_keys=True)+'\n')
        f.flush()
        os.fsync(f.fileno())
def file_meta(path):
    return {'path':path.name,'sha256':c.sha(path),'bytes':path.stat().st_size}
def caught(signum,_):
    global stop_signal
    stop_signal=signum
def machine():
    u=os.uname()
    topology=Path('/sys/devices/system/cpu')/f'cpu{c.CPU}'/'topology'
    fields={}
    for field in ('physical_package_id','core_id','thread_siblings_list'):
        p=topology/field
        fields[field]=p.read_text().strip() if p.is_file() else None
    return {'host':u.nodename,'kernel':u.release,'arch':u.machine,
            'boot_id':Path('/proc/sys/kernel/random/boot_id').read_text().strip(),
            'topology':fields,'python':platform.python_version(),
            'timeout_sha256':c.sha(c.TIMEOUT),'environment':ENV,
            'control_wait':'pidfd+signal-pipe/passive'}
def kill_group(proc):
    if proc.poll() is not None:
        return
    try:
        os.killpg(proc.pid,signal.SIGTERM)
    except ProcessLookupError:
        pass
    try:
        proc.wait(timeout=c.KILL_S)
        return
    except subprocess.TimeoutExpired:
        pass
    try:
        os.killpg(proc.pid,signal.SIGKILL)
    except ProcessLookupError:
        pass
    proc.wait()

def wait_passive(proc,wake,deadline):
    # Only one active wait during the measured binary. A Popen timeout loop
    # periodically wakes on this same CPU, so don't use it in the normal path.
    if proc.poll() is not None:
        return None
    try:
        pid=os.pidfd_open(proc.pid)
    except ProcessLookupError:
        proc.wait()
        return None
    try:
        p=select.poll()
        p.register(pid,select.POLLIN|select.POLLERR|select.POLLHUP)
        p.register(wake,select.POLLIN)
        while True:
            if stop_signal:
                return 'signal'
            left=deadline-time.monotonic_ns()
            if left<=0:
                return 'total-budget'
            events=p.poll((left+999999)//1000000)
            if any(fd==pid for fd,_ in events):
                proc.wait()
                return None
            if any(fd==wake for fd,_ in events):
                if stop_signal:
                    return 'signal'
                # A signal other than the ones observed by this runner.
                try: os.read(wake,4096)
                except BlockingIOError: pass
    finally:
        os.close(pid)

def run_child(stage,out,fd,wake,job,deadline):
    c.need_eligible_job(job)
    relative=job['command']
    target=[str(stage/'bench_morton_3d'),*relative[1:]]
    mark=stamp()
    left=(deadline-mark['mono_ns'])/1e9
    # Child watchdog plus a separate budget for kill and serialization.
    seconds=min(c.CHILD_CAP_S,left-c.KILL_S-1.0)
    if stop_signal or seconds<=0:
        return {'job':job,'state':'not-started','reason':'signal' if stop_signal else 'total-budget',
                'start':None,'finish':stamp(),'stdout':None,'stderr':None,'returncode':None}
    watchdog=f'{seconds:.6f}s'
    argv=[str(c.TIMEOUT),'--foreground',f'--kill-after={c.KILL_S}s',watchdog,*target]
    raw_out=out/f"{job['serial']:03d}.stdout"
    raw_err=out/f"{job['serial']:03d}.stderr"
    proc=None
    actual=None
    reason=None
    status=None
    with raw_out.open('xb') as f, raw_err.open('xb') as e:
        start=stamp()
        try:
            proc=subprocess.Popen(argv,cwd=stage,env=ENV,stdin=subprocess.DEVNULL,
                                  stdout=f,stderr=e,start_new_session=True,pass_fds=(fd,))
            try:
                actual=sorted(os.sched_getaffinity(proc.pid))
                if actual!=[c.CPU]:
                    reason='child-affinity'
                    kill_group(proc)
            except ProcessLookupError:
                # Runner is pinned and the start is by inheritance. If too
                # short to probe from /proc, keep that explicit in the record.
                actual='exited-before-probe; pinned-parent-inheritance'
            if reason is None and proc.poll() is None:
                reason=wait_passive(proc,wake,deadline)
                if reason is not None:
                    kill_group(proc)
            status=proc.returncode
        except (OSError,RuntimeError) as exc:
            reason=reason or f'cannot-run: {type(exc).__name__}: {exc}'
        finally:
            if proc is not None and proc.poll() is None:
                kill_group(proc)
        finish=stamp()
    if reason is None and status!=0:
        reason='child-watchdog-or-error: '+str(status)
    if reason is None and raw_err.stat().st_size!=0:
        reason='unexpected stderr'
    if reason is None:
        try:
            c.actual_stdout(raw_out.read_bytes(),job)
        except ValueError as exc:
            reason='unexpected stdout: '+str(exc)
    return {'job':job,'state':'ok' if reason is None else 'failed','reason':reason,
            'argv':argv,'start':start,'finish':finish,'returncode':status,
            'wrapper_pid':proc.pid if proc is not None else None,
            'wrapper_affinity':actual,'watchdog_seconds':watchdog,
            'stdout':file_meta(raw_out),'stderr':file_meta(raw_err)}

def run(args):
    start=stamp()
    stage,hashes,exact,jobs=c.verify_stage(args.stage)
    chosen=[j for j in jobs if j['phase']==args.phase and j['block'] in args.blocks]
    c.need(len(chosen)==12*len(args.blocks),'not a six-tape whole-block window')
    deadline=start['mono_ns'] + args.limit_s*10**9
    out=args.out.resolve()
    c.need(not out.is_relative_to(stage),'write outside the frozen read-only benchmark')
    c.need(time.monotonic_ns()<deadline,'preflight took all approved time; no benchmark launched')
    c.need(hasattr(os,'pidfd_open') and hasattr(os,'pipe2'),'passive Linux process wait unavailable')
    pcpu=sorted(os.sched_getaffinity(0))
    c.need(c.CPU in pcpu,'CPU6 unavailable')
    os.sched_setaffinity(0,{c.CPU})
    affinity=sorted(os.sched_getaffinity(0))
    c.need(affinity==[c.CPU],'could not pin runner to CPU6')
    os.mkdir(out)
    raw=out/'raw'
    raw.mkdir()
    journal=out/'records.jsonl'
    journal.touch(exist_ok=False)
    signals=(signal.SIGTERM,signal.SIGINT)
    for k in signals:
        signal.signal(k,caught)
    hdr={'version':1,'scope':SCOPE,'phase':args.phase,'blocks':args.blocks,
         'window_id':args.window_id,'approved_limit_seconds':args.limit_s,
         'selected_job_serials':[x['serial'] for x in chosen],'planned':len(chosen),
         'start':start,'deadline_mono_ns':deadline,'machine':machine(),
         'worker_cpu':c.CPU,'inherited_affinity':pcpu,'runner_affinity':affinity,
         'root_hashes':hashes,'exact_13_logs':exact,'sources':c.own_hashes(),
         'stage':str(stage),'no_other_heavy_work_confirmation':args.isolated_confirmed}
    json_new(out/'window-plan.json',hdr)
    acquired=None
    released=None
    reason=None
    rows=[]
    ident=None
    fd=None
    wake,notice=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC)
    prior=signal.set_wakeup_fd(notice)
    try:
        fd=os.open(c.LOCK,os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW)
        what=os.fstat(fd)
        c.need(stat.S_ISREG(what.st_mode),'shared lock must be a regular file')
        ident={'path':str(c.LOCK),'device':what.st_dev,'inode':what.st_ino}
        try:
            fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError:
            reason='shared-exclusive-busy; no commands started'
        else:
            acquired=stamp()
            append(out/'lock.jsonl',{'event':'acquire-ex','when':acquired,'identity':ident})
            if stop_signal:
                reason='signal before first command'
            if reason is None:
                for job in chosen:
                    record=run_child(stage,raw,fd,wake,job,deadline)
                    append(journal,record)
                    rows.append(record)
    except (OSError,ValueError) as exc:
        reason=f'window error: {type(exc).__name__}: {exc}'
    finally:
        signal.set_wakeup_fd(prior)
        os.close(wake)
        os.close(notice)
        if fd is not None:
            # If Python is externally killed, a running watchdog inherits the
            # same FD. It retains exclusivity until its bounded child exits.
            os.close(fd)
            if acquired is not None:
                released=stamp()
                append(out/'lock.jsonl',{'event':'release-close','when':released,'identity':ident})
    if len(rows)!=len(chosen):
        drawn={r['job']['serial'] for r in rows}
        for job in chosen:
            if job['serial'] not in drawn:
                record={'job':job,'state':'not-started','reason':reason or 'incomplete-window',
                        'start':None,'finish':stamp(),'stdout':None,'stderr':None,'returncode':None}
                append(journal,record)
                rows.append(record)
    hashed_post={name:c.sha(stage/name) for name in c.PINS}
    if hashed_post!=hashes:
        reason='frozen provenance changed after run'
    finished=stamp()
    counts={x:sum(r['state']==x for r in rows) for x in ('ok','failed','not-started')}
    if int(finished['mono_ns'])>deadline:
        reason=reason or 'total budget exceeded (including capture)'
    complete=reason is None and acquired is not None and released is not None and counts['ok']==len(chosen)
    result={'status':'complete' if complete else 'incomplete','reason':reason,'counts':counts,
            'finish':finished,'lock_identity':ident,'acquired':acquired,'released':released,
            'post_hashes':hashed_post,'journal_sha256':c.sha(journal),'signal':stop_signal,
            'window_plan_sha256':c.sha(out/'window-plan.json')}
    json_new(out/'window-result.json',result)
    print(json.dumps({'status':result['status'],'output':str(out),'counts':counts,
                      'acquired':acquired,'released':released,'reason':reason},sort_keys=True))
    return 0 if complete else 1

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('stage',type=Path)
    a.add_argument('--authorize-window',action='store_true',help=FUTURE)
    a.add_argument('--phase',choices=c.PHASES)
    a.add_argument('--blocks',type=int,nargs='+',choices=c.BLOCKS)
    a.add_argument('--out',type=Path)
    a.add_argument('--limit-s',type=int)
    a.add_argument('--window-id')
    a.add_argument('--isolated-confirmed',action='store_true')
    p=a.parse_args()
    c.need(sys.flags.optimize==0,'no -O for this evidence tool')
    if not p.authorize_window:
        c.need(not any((p.phase,p.blocks,p.out,p.limit_s,p.window_id,p.isolated_confirmed)),
               'run options require an approved window')
        _,hashes,exact,jobs=c.verify_stage(p.stage)
        print(json.dumps({'status':'preflight-only: no benchmarking', 'exact_logs':len(exact),
                          'frozen_precomputed_tape_total':len(jobs),'root_hashes':hashes},sort_keys=True))
        return 0
    c.need(p.phase and p.blocks and p.out and p.limit_s and p.window_id and p.isolated_confirmed,
           'select phase / blocks / output / deadline / window ID and confirm isolation')
    c.need(8<=p.limit_s<=900,'approved outer deadline outside tool range')
    c.need(p.blocks==list(range(p.blocks[0],p.blocks[0]+len(p.blocks))),'blocks must be contiguous and in order')
    return run(p)

if __name__=='__main__':
    try:
        raise SystemExit(main())
    except (ValueError,OSError,KeyboardInterrupt) as exc:
        print('precomputed tape runner blocked: '+str(exc),file=sys.stderr)
        raise SystemExit(2)
