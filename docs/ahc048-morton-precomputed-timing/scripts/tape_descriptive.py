#!/usr/bin/env python3
"""Exact rational, descriptive analysis only; no process execution or adoption gate."""
from fractions import Fraction as F

import tape_common as c

METRICS=('build_wall_ns','build_cpu_ns','query_wall_ns_per_1000','query_cpu_ns_per_1000')
NATIVE_ARMS=('old-native-live','new-native-c64-live')
NATIVE_AGG_SHA='214518770bd91ffb457f51bde69b19ba35db0f704332fc885836c73a87ea303d'

def med(values):
    a=sorted(F(x) for x in values)
    c.need(bool(a),'empty median')
    m=len(a)
    return (a[(m-1)//2]+a[m//2])/2

def show(x):
    f=F(x)
    return {'exact':str(f),'approx':float(f)}

def display(h):
    return {k:show(x) for k,x in h.items()}

def process_parts(build,query):
    passes,n,wall,cpu=query
    c.need(passes>0 and n>0,'query count missing')
    return {'build_wall_ns':med(z[1] for z in build),'build_cpu_ns':med(z[2] for z in build),
            'drop_wall_ns':med(z[3] for z in build),'drop_cpu_ns':med(z[4] for z in build),
            'query_wall_ns_per_1000':F(1000*wall,n),'query_cpu_ns_per_1000':F(1000*cpu,n),
            'query_count':n,'passes':passes}

def describe(timings):
    expected={(p,b,t,a) for p in c.PHASES for b in c.BLOCKS for t in c.TAPES for a in c.AB}
    c.need(len(expected)==96 and set(timings)==expected,'incomplete or extra timing slots')
    old,new=c.AB
    result,sums={}, {a:{m:F(0) for m in METRICS} for a in c.AB}
    for t in c.TAPES:
        own={(a,b):process_parts(timings['build',b,t,a],timings['query',b,t,a])
             for a in c.AB for b in c.BLOCKS}
        pairs={b:{metric:own[new,b][metric]/own[old,b][metric] for metric in METRICS}
               for b in c.BLOCKS}
        m={a:{key:med(own[a,b][key] for b in c.BLOCKS) for key in own[a,0]} for a in c.AB}
        if t in c.TYPICAL:
            for a in c.AB:
                for key in METRICS: sums[a][key]+=m[a][key]
        result[t]={'cohort':'typical' if t in c.TYPICAL else 'stress',
                   'arm_4block_medians':{a:display(m[a]) for a in c.AB},
                   'median_of_paired_ratios':{k:show(med(pairs[b][k] for b in c.BLOCKS)) for k in METRICS},
                   'ratio_of_arm_medians':{k:show(m[new][k]/m[old][k]) for k in METRICS},
                   'per_block':[
                       {'block':b,'arms':{a:display(own[a,b]) for a in c.AB},
                        'pair_order':list(reversed(c.AB)) if c.MASKS[b][0] else list(c.AB),
                        'query_order':c.MASKS[b][1],
                        'paired_ratios':display(pairs[b])} for b in c.BLOCKS]}
    return {'status':'complete_descriptive','decision':'not an adoption gate; native rejection unchanged',
            'typical_three_separate_totals':{a:display(sums[a]) for a in c.AB},
            'typical_three_separate_ratios_new_over_old':{k:show(sums[new][k]/sums[old][k]) for k in METRICS},
            'stress_summary':'stress is reported per tape, not pooled into typical',
            'by_tape':result}

def check_ref(parent,summary_sha,tape):
    proof=parent['proof']
    c.need(parent['status'] in ('passed_prespecified_artificial_gate','failed_prespecified_artificial_gate') and
           proof['scope']=='artificial q16, exact nearest-neighbor native-live; no contest inference' and
           proof['aggregator_sha256']==NATIVE_AGG_SHA and proof['expected_jobs']==proof['valid_checked_jobs']==96 and
           proof['source_hashes']==c.PINS and not proof['missing_slots'] and not proof['problems'],
           'native reference not from complete frozen prior experiment')
    current=tape['proof']
    c.need(current['expected_jobs']==current['valid_checked_jobs']==96 and
           proof['source_hashes']==current['source_hashes'] and
           proof['exact_13_immutable_logs']==current['exact_13_immutable_logs'],
           'native and tape do not share frozen binary, source, or exact logs')
    c.need(set(parent['by_tape'])==set(tape['by_tape'])==set(c.TAPES),'native reference tape mismatch')
    past_windows=proof['windows']
    tape_windows=current['windows']
    c.need(bool(past_windows) and bool(tape_windows),'no reference clocks')
    # Same host/cpu/tool binary, but NOT a shared pair or randomized
    # four-arm trial: previous and new build+query windows are separate.
    matched=('host','kernel','arch','boot_id','topology','environment','timeout_sha256','control_wait')
    ref_host=past_windows[0]['machine']
    c.need(all(all(r['machine'][k]==ref_host[k] for k in matched) for r in [*past_windows,*tape_windows]),
           'native reference hardware/watchdog metadata differs')
    c.need(max(w['released']['mono_ns'] for w in past_windows) <
           min(w['acquired']['mono_ns'] for w in tape_windows),'not later separate windows')
    out={}
    for t in c.TAPES:
        out[t]={}
        older=parent['by_tape'][t]['arm_4block_medians']
        newest=tape['by_tape'][t]['arm_4block_medians']
        for a,b in zip(NATIVE_ARMS,c.AB):
            out[t][a+' -> '+b]={}
            for k in METRICS:
                x,y=F(older[a][k]['exact']),F(newest[b][k]['exact'])
                c.need(x>0 and y>0,'non-positive native/tape median')
                out[t][a+' -> '+b][k]={
                    'native_median':show(x),'tape_median':show(y),'tape_over_native':show(y/x)}
    return {'status':'cross-window context only; no per-factor attribution',
            'source_summary_sha256':summary_sha,'retained_native_status':parent['status'],
            'note':'generation, bounds source, and query conversion differ; measurement windows also differ; not a paired effect',
            'tape_over_native_by_tape':out}
