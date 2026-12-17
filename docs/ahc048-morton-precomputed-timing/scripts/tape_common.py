#!/usr/bin/env python3
"""Range guard and immutable proof for six q16 precomputed tape-live comparisons only."""
from pathlib import Path
import re

import native_common as n
from native_common import (BLOCKS,CHILD_CAP_S,CPU,KILL_S,LOCK,MASKS,PHASES,PINS,STRESS,
                           TAPES,TIMEOUT,TYPICAL,actual_stdout,need,sha,strict_json)

AB=('old-tape-live','new-tape-c64-live')
LEDGER='tape-live-six-preregistered.json'
LEDGER_SHA='ae31e7651354f7e09373c2882bc7e71a9bc323d9e72dbebb7c1c491b6ebec88d'
NATIVE_COMMON_SHA='0a69c4abe9cfdcacca1cc588a01dfa09deede2929be482f3921160c0d354464c'
HOME=Path(__file__).resolve().parent

def own_hashes():
    return {k:sha(HOME/k) for k in ('run_tape_window.py','summarize_tape.py','tape_descriptive.py',
                                    'tape_common.py','native_common.py',LEDGER)}

def need_eligible_job(job):
    """Second, immediate guard just before spawn, independent of CLI/ledger filters."""
    phase,arm,tape,block,side=[job[k] for k in ('phase','arm','tape','block','order_in_pair')]
    need(phase in PHASES and arm in AB and tape in TAPES and
         type(block) is int and block in BLOCKS and type(side) is int and side in (0,1),
         'only the two precomputed live arms on six q16 tapes are authorized')
    flip,dir_=MASKS[block]
    need(arm==AB[1-side if flip else side],'wrong old/new order for the block')
    count=16 if phase=='build' else 24
    direction=None if phase=='build' else dir_
    need(job['query_order']==direction and job['repetitions']==count and
         job['queries_per_pass']==1000,'different fixed work/order')
    cmd=job['command']
    expected=['./bench_morton_3d',phase,'tapes/'+tape,arm,str(count)]
    if direction is not None:
        expected.append(direction)
    need(type(cmd) is list and len(cmd)==len(expected)+1 and cmd[:-1]==expected and
         re.fullmatch(r'[0-9a-f]{1,16}',cmd[-1]) is not None,'unsafe/mismatched executable, arguments, or digest')
    return True

def verify_stage(path):
    need(sha(HOME/'native_common.py')==NATIVE_COMMON_SHA,'native proof helper changed')
    need(sha(HOME/LEDGER)==LEDGER_SHA,'frozen precomputed subset differs')
    frozen=strict_json(HOME/LEDGER)
    stage,upstream,exact,native_jobs=n.verify_stage(path)
    need(frozen['upstream_sha256']==upstream==PINS and
         frozen['fixed_native_population']==list(TAPES) and
         frozen['cohorts']=={'typical':list(TYPICAL),'stress':list(STRESS)} and
         frozen['q16_exact_readback']=={k:exact[k] for k in TAPES},'ledger not joined to exact verifies')
    plan=strict_json(stage/'bound-plan.json')
    canonical=[(i,r) for i,r in enumerate(plan['timing']) if r['pair']=='tape-live' and r['tape'] in TAPES]
    need(len(frozen['timing_rows'])==len(canonical)==48,'precomputed roster must have 48 pairs')
    jobs=[]
    manifest={row['tape']:row for row in strict_json(stage/'tapes/manifest.json')['rows']}
    for phase in PHASES:
        repeats=16 if phase=='build' else 24
        for block,(flip,qdir) in enumerate(MASKS):
            arms=list(reversed(AB)) if flip else list(AB)
            for tape in (reversed(TAPES) if flip else TAPES):
                j=len(jobs)//2
                index,original=canonical[j]
                saved=frozen['timing_rows'][j]
                truth=manifest[tape]
                need(saved['upstream_timing_index']==index and saved['frozen_row']==original and
                     saved['queries_per_pass']==truth['queries']==1000 and truth['tubes'] in (15,17,20),
                     'subset row not exactly in bound-plan')
                need(saved['same_ranked_point_bytes']==truth['sha_parts']['entries'] and
                     saved['same_warm_ordinal_bytes']==truth['sha_parts']['warm'] and
                     saved['same_query_bytes']==truth['sha_parts']['queries'] and
                     saved['exact_verifier_stdout_sha256']==exact[tape]['stdout_sha256'],
                     'tape point/warm/query or prior exact digest provenance differs')
                ref=[{'serial':nat['serial'],'arm':nat['arm'],'command':nat['command']}
                     for nat in native_jobs if nat['phase']==phase and nat['block']==block and nat['tape']==tape]
                need(saved['comparison_native_same_block']==ref and len(ref)==2,'native pairing provenance differs')
                qorder=None if phase=='build' else qdir
                expected_head={'pair':'tape-live','phase':phase,'block':block,'tape':tape,'order':arms,
                               'repetitions':repeats,'query_order':qorder,'tape_sha':truth['sha256']}
                need({k:v for k,v in original.items() if k!='commands'}==expected_head and
                     len(original['commands'])==2,'bound plan order/condition changed')
                d=exact[tape]['digest'][qorder or 'first']
                for side,cmd in enumerate(original['commands']):
                    need(cmd[-1]==d,'not bound to the exact check digest')
                    job={'serial':len(jobs),'phase':phase,'block':block,'tape':tape,'arm':arms[side],
                         'order_in_pair':side,'queries_per_pass':truth['queries'],'tape_sha256':truth['sha256'],
                         'repetitions':repeats,'query_order':qorder,'command':cmd}
                    need_eligible_job(job)
                    jobs.append(job)
    need(len(jobs)==96,'precomputed denominator is exactly 96')
    return stage,upstream,exact,jobs
