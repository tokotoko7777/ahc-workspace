#!/usr/bin/env python3
"""Only static frozen-asset checks and fabricated arithmetic. No wall clock or subprocess."""
import argparse
from copy import deepcopy
import json
from pathlib import Path

import tape_common as c
from tape_descriptive import METRICS,NATIVE_AGG_SHA,NATIVE_ARMS,check_ref,describe,process_parts

def reject(fn):
    try:
        fn()
    except ValueError:
        return
    raise AssertionError('accepted out-of-scope or incomplete toy input')

def variants(qjob):
    edits=[
        ('old-native-live','native old'),('new-native-c64-live','native new'),
        ('old-tape-off','tape no-clock'),('new-tape-wide-off','wide'),
        ('flat-owned','flat')]
    for arm,label in edits:
        x=deepcopy(qjob);x['arm']=arm;x['command'][3]=arm
        yield x,label
    x=deepcopy(qjob);x['phase']='memory';x['command'][1]='memory'
    yield x,'memory'
    x=deepcopy(qjob);x['tape']='tiny-hot33.m3t';x['command'][2]='tapes/'+x['tape']
    yield x,'small N'
    x=deepcopy(qjob);x['command'][0]='/tmp/another-binary'
    yield x,'alternate binary'
    x=deepcopy(qjob);x['command'].append('--rogue')
    yield x,'extra argument'
    x=deepcopy(qjob);x['command'][-2]='reverse' if qjob['query_order']=='forward' else 'forward'
    yield x,'query order changed'
    x=deepcopy(qjob);x['command'][-1]='nondigest'
    yield x,'unbound digest shape'
    x=deepcopy(qjob);x['order_in_pair']=1-qjob['order_in_pair']
    yield x,'flip old/new'
    x=deepcopy(qjob);x['command'][3]='old-native-live'
    yield x,'arm label/command mismatch'
    x=deepcopy(qjob);x['command'][-3]='25';x['repetitions']=25
    yield x,'changed work'

def toy():
    data={}
    for tape in c.TAPES:
        for block in c.BLOCKS:
            for idx,arm in enumerate(c.AB):
                build_ns=1000+200*idx
                query_ns=1000-200*idx
                n=24*(1+idx)
                data['build',block,tape,arm]=[(i,build_ns,build_ns//2,999000+idx,67000)
                                               for i in range(16)]
                data['query',block,tape,arm]=(n,n*1000,n*query_ns,n*(query_ns//2))
    result=describe(data)
    assert result['status']=='complete_descriptive' and 'gate' not in result
    assert result['typical_three_separate_ratios_new_over_old']['build_wall_ns']['exact']=='6/5'
    assert result['typical_three_separate_ratios_new_over_old']['query_wall_ns_per_1000']['exact']=='4/5'
    assert result['by_tape'][c.STRESS[0]]['ratio_of_arm_medians']['query_cpu_ns_per_1000']['exact']=='4/5'
    p=process_parts(data['build',0,c.TAPES[0],c.AB[1]],data['query',0,c.TAPES[0],c.AB[1]])
    assert p['query_count']==48_000 and p['query_wall_ns_per_1000']==800 and p['drop_wall_ns']==999001
    missing=dict(data);missing.pop(('query',2,c.STRESS[0],c.AB[0]))
    reject(lambda:describe(missing))

    sample_machine={'host':'fictional','kernel':'fictional','arch':'fictional','boot_id':'fictional',
                    'topology':{},'environment':{},'timeout_sha256':'fictional','control_wait':'fictional'}
    proof={'scope':'artificial q16, exact nearest-neighbor native-live; no contest inference',
           'aggregator_sha256':NATIVE_AGG_SHA,'expected_jobs':96,'valid_checked_jobs':96,
           'missing_slots':[],'problems':[],'source_hashes':c.PINS,'exact_13_immutable_logs':{'toy':True},
           'windows':[{'machine':sample_machine,'released':{'mono_ns':500}}]}
    parent={'status':'failed_prespecified_artificial_gate','proof':proof,'by_tape':{}}
    for t in c.TAPES:
        parent['by_tape'][t]={'arm_4block_medians':{a:{k:{'exact':'1000'} for k in METRICS}
                                                   for a in NATIVE_ARMS}}
    result['proof']={**proof,'windows':[{'machine':sample_machine,'acquired':{'mono_ns':1000}}]}
    ref=check_ref(parent,'fictional SHA (not a result)',result)
    assert 'cross-window' in ref['status']
    assert ref['retained_native_status']=='failed_prespecified_artificial_gate'
    x=ref['tape_over_native_by_tape'][c.TYPICAL[0]]
    assert x['new-native-c64-live -> new-tape-c64-live']['build_wall_ns']['tape_over_native']['exact']=='6/5'
    result['proof']['windows'][0]['acquired']['mono_ns']=300
    reject(lambda:check_ref(parent,'fictional SHA (not a result)',result))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('frozen_stage',type=Path)
    a=p.parse_args()
    _,hashes,exact,jobs=c.verify_stage(a.frozen_stage)
    assert hashes==c.PINS and len(exact)==13 and len(jobs)==96
    assert {j['arm'] for j in jobs}==set(c.AB)
    assert [j['serial'] for j in jobs]==list(range(96))
    assert all(c.need_eligible_job(j) for j in jobs)
    first_q=next(j for j in jobs if j['phase']=='query')
    rejected=[]
    for job,label in variants(first_q):
        reject(lambda:c.need_eligible_job(job))
        rejected.append(label)
    toy()
    print(json.dumps({'source_checks':'read-only frozen plan/binary/tapes/exact logs',
                      'allowed_static_jobs':len(jobs),'exact_sources':len(exact),
                      'rejected_command_toys':rejected,
                      'arithmetic_toys':['build and query independent','normalize by actual queries',
                                         'all 96 required','no adoption gate','cross-window only and overlap refused'],
                      'execution':'none: no subprocess, clocks, CPU lock, compiler, RSS or solver'},
                     indent=2,sort_keys=True))

if __name__=='__main__':main()
