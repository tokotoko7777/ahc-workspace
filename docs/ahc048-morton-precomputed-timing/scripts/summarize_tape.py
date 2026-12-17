#!/usr/bin/env python3
"""Recalculate the prespecified artificial native-live decision from raw logs. No processes."""
from collections import Counter
from fractions import Fraction as F
from hashlib import sha256
import argparse
import json
from pathlib import Path
import re
import sys

import tape_common as c
from tape_descriptive import check_ref, describe

SCOPE='artificial q16, exact nearest-neighbor precomputed tape-live; no contest inference or adoption gate'
AFFINITY_EXITS='exited-before-probe; pinned-parent-inheritance'
ENV={'LC_ALL':'C','LANG':'C','TZ':'UTC','PATH':'/usr/bin:/bin'}

def mono(p):
    c.need(isinstance(p,dict) and set(p)=={'unix_ns','mono_ns'} and
           type(p['mono_ns']) is int and p['mono_ns']>0 and
           type(p['unix_ns']) is int and p['unix_ns']>0,'clock stamp evidence missing')
    return p['mono_ns']

def read_journal(path):
    return [json.loads(s) for s in path.read_bytes().splitlines()]

def capture(path,meta,name):
    c.need(meta['path']==name,'wrong capture file name')
    file=path/'raw'/name
    data=file.read_bytes()
    c.need(meta['sha256']==sha256(data).hexdigest() and meta['bytes']==len(data),'capture SHA/size mismatch')
    return data

def read_window(path,source,exact,jobs):
    plan=c.strict_json(path/'window-plan.json')
    result=c.strict_json(path/'window-result.json')
    j=path/'records.jsonl'
    c.need(result['window_plan_sha256']==c.sha(path/'window-plan.json') and
           result['journal_sha256']==c.sha(j),'run-log hash mismatch')
    c.need(plan['root_hashes']==source==result['post_hashes'] and plan['exact_13_logs']==exact,
           'asset or exact verifier mismatch')
    c.need(plan['sources']==c.own_hashes() and plan['stage']!='','runner source mismatch')
    c.need(plan['worker_cpu']==c.CPU and plan['runner_affinity']==[c.CPU] and
           c.CPU in plan['inherited_affinity'] and plan['no_other_heavy_work_confirmation'] is True and
           plan['machine']['environment']==ENV and
           plan['machine']['control_wait']=='pidfd+signal-pipe/passive','CPU/exclusivity policy mismatch')
    phase,blocks=plan['phase'],plan['blocks']
    c.need(phase in c.PHASES and blocks and
           blocks==list(range(blocks[0],blocks[0]+len(blocks))) and all(x in c.BLOCKS for x in blocks),
           'window order changed')
    expected=[k for k in jobs if k['phase']==phase and k['block'] in blocks]
    c.need(plan['planned']==len(expected)==12*len(blocks) and
           plan['selected_job_serials']==[r['serial'] for r in expected],'window roster differs')
    records=read_journal(j)
    counts=Counter(r['state'] for r in records)
    c.need(len(records)==len(expected) and all(r['job']==k for r,k in zip(records,expected)),
           'job sequence/metadata mismatch')
    c.need(result['counts']=={x:counts[x] for x in ('ok','failed','not-started')},'job count mismatch')
    c.need(result['status']=='complete' and counts['ok']==len(expected) and
           result['reason'] is None and not result['signal'],f'incomplete window; {dict(counts)}')

    start=mono(plan['start'])
    acquire=mono(result['acquired'])
    release=mono(result['released'])
    end=mono(result['finish'])
    c.need(8<=plan['approved_limit_seconds']<=900 and
           plan['deadline_mono_ns']==start+plan['approved_limit_seconds']*10**9 and
           start<=acquire<release<=end<=plan['deadline_mono_ns'],'lock/deadline chronology')
    lk=result['lock_identity']
    c.need(lk['path']==str(c.LOCK) and lk['inode']>0,'wrong shared exclusive path')
    c.need(read_journal(path/'lock.jsonl')==[
        {'event':'acquire-ex','when':result['acquired'],'identity':lk},
        {'event':'release-close','when':result['released'],'identity':lk}],'lock raw chronology mismatch')
    c.need({x.name for x in (path/'raw').iterdir()}==
           {f"{k['serial']:03d}.{ext}" for k in expected for ext in ('stdout','stderr')},'unexpected raw capture set')
    previous=acquire
    got={}
    for record,k in zip(records,expected):
        c.need_eligible_job(k)
        s,f=mono(record['start']),mono(record['finish'])
        c.need(previous<=s<f<=release,'serial arms overlap or outside lock')
        previous=f
        c.need(record['wrapper_affinity'] in ([c.CPU],AFFINITY_EXITS) and
               record['returncode']==0 and record['reason'] is None and record['wrapper_pid']>0,
               'runner status/CPU incorrect')
        watchdog=record['watchdog_seconds']
        c.need(re.fullmatch(r'[0-9]{1,2}\.[0-9]{6}s',watchdog) is not None and
               0<F(watchdog[:-1])<=c.CHILD_CAP_S,'process watchdog not pinned')
        c.need(record['argv']==[str(c.TIMEOUT),'--foreground',f'--kill-after={c.KILL_S}s',watchdog,
                                str(Path(plan['stage'])/'bench_morton_3d'),*k['command'][1:]],
               'executed command not frozen plan')
        serial=f"{k['serial']:03d}"
        data=capture(path,record['stdout'],serial+'.stdout')
        err=capture(path,record['stderr'],serial+'.stderr')
        c.need(err==b'','benchmark stderr is not empty')
        got[k['phase'],k['block'],k['tape'],k['arm']]=c.actual_stdout(data,k)
    info={'path':str(path),'window_id':plan['window_id'],'phase':phase,'blocks':blocks,
          'planned':len(expected),'acquired':result['acquired'],'released':result['released'],
          'first_serial':expected[0]['serial'],'last_serial':expected[-1]['serial'],
          'raw_journal_sha256':result['journal_sha256'],'machine':plan['machine'],
          'lock_identity':lk,'root_hashes':source}
    return got,info

def compute(stage,folders):
    _,source,exact,jobs=c.verify_stage(stage)
    logs={}
    windows=[]
    failures=[]
    for p in folders:
        try:
            g,window=read_window(p,source,exact,jobs)
            c.need(not logs.keys()&g.keys(),'activated duplicate slot in input windows')
            logs.update(g)
            windows.append(window)
        except (ValueError,OSError,KeyError,TypeError) as e:
            failures.append({'window':str(p),'error':str(e)})
    windows.sort(key=lambda w:mono(w['acquired']))
    actual_intervals=[(w['first_serial'],w['last_serial']) for w in windows]
    if windows:
        if not all(w['machine']==windows[0]['machine'] and w['lock_identity']==windows[0]['lock_identity'] for w in windows):
            failures.append({'error':'windows use different machine/boot/affinity topology/lock identity'})
        if any(mono(x['released'])>mono(y['acquired']) for x,y in zip(windows,windows[1:])):
            failures.append({'error':'window exclusivity intervals overlap'})
        if not all(b+1==cc for (_,b),(cc,_) in zip(actual_intervals,actual_intervals[1:])):
            failures.append({'error':'windows not in frozen build-then-query/block order'})
        if len({w['window_id'] for w in windows})!=len(windows):
            failures.append({'error':'duplicate window ID'})
    expected={(k['phase'],k['block'],k['tape'],k['arm']) for k in jobs}
    missing=sorted(expected-logs.keys())
    proof={'scope':SCOPE,'source_hashes':source,'runner_hashes':c.own_hashes(),
           'aggregator_sha256':c.sha(Path(__file__)),'exact_13_immutable_logs':exact,
           'expected_jobs':96,'valid_checked_jobs':len(logs),'windows':windows,
           'missing_slots':missing,'problems':failures}
    if missing or failures:
        return {'status':'unjudged','proof':proof}
    return {**describe(logs),'proof':proof}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('stage',type=Path)
    p.add_argument('window',nargs='*',type=Path)
    p.add_argument('--native-summary',type=Path)
    p.add_argument('--native-summary-sha')
    a=p.parse_args()
    try:
        out=compute(a.stage,[w.resolve() for w in a.window])
    except (ValueError,OSError,KeyError,TypeError) as e:
        out={'status':'unjudged','proof':{'scope':SCOPE,'expected_jobs':96,'valid_checked_jobs':0,
                                        'problems':[{'error':str(e)}]}}
    if a.native_summary is not None or a.native_summary_sha is not None:
        try:
            c.need(out['status']=='complete_descriptive','tape data incomplete')
            c.need(a.native_summary is not None and a.native_summary_sha is not None and
                   re.fullmatch(r'[0-9a-f]{64}',a.native_summary_sha) is not None,'need both native file and its SHA')
            c.need(c.sha(a.native_summary)==a.native_summary_sha,'native summary hash mismatch')
            previous=c.strict_json(a.native_summary)
            c.need(c.sha(a.native_summary)==a.native_summary_sha,'native summary changed while reading')
            out['native_reference']=check_ref(previous,a.native_summary_sha,out)
        except (ValueError,OSError,KeyError,TypeError,ZeroDivisionError) as e:
            out['native_reference']={'status':'unavailable; precomputed results unchanged','reason':str(e)}
    print(json.dumps(out,ensure_ascii=False,sort_keys=True,indent=2))
    return 2 if out['status']=='unjudged' else 0

if __name__=='__main__':
    raise SystemExit(main())
