#!/usr/bin/env python3
"""Fictional arithmetic and capture-parse toy only. No clock, bench, or real path."""
from copy import deepcopy
from fractions import Fraction as F
import json

import native_common as c
import summarize_native as s

old,new=c.AB

def fill(d,t,b,arm,w=1000,cpu=800,m=24):
    k=w//2
    kc=cpu//2
    # Deliberate large drop time: accidentally including it would fail.
    d['build',b,t,arm]=[(r,k,kc,9812347 if arm==new else 17,37) for r in range(16)]
    d['query',b,t,arm]=(m,1000*m,(w-k)*m,(cpu-kc)*m)

def baseline(typical_new=960, typical_cpu=790):
    d={}
    for t in c.TAPES:
        for b in c.BLOCKS:
            fill(d,t,b,old)
            fill(d,t,b,new,w=typical_new if t in c.TYPICAL else 1080,
                 cpu=typical_cpu if t in c.TYPICAL else 800)
    return d

def reject(fn):
    try:
        fn()
    except ValueError:
        return
    raise AssertionError('expected fail closed')

def main():
    base=baseline()
    z=s.combine(base)
    assert z['status']=='passed_prespecified_artificial_gate'
    assert z['typical']['wall_ratio']['exact']=='24/25'
    assert z['typical']['cpu_ratio']['exact']=='79/80'
    assert s.combine(baseline(970))['gate']['typical_wall_le_0_97'] is True
    assert s.combine(baseline(971))['gate']['typical_wall_le_0_97'] is False
    assert s.combine(baseline(960,800))['gate']['typical_cpu_lt_1'] is False
    a=s.process_parts(base['build',0,c.TYPICAL[0],old],base['query',0,c.TYPICAL[0],old])
    deep=deepcopy(base)
    fill(deep,c.TYPICAL[0],0,old,m=48)
    aa=s.process_parts(deep['build',0,c.TYPICAL[0],old],deep['query',0,c.TYPICAL[0],old])
    assert aa['combo_wall_ns']==a['combo_wall_ns']==1000 and aa['query_count']==48000
    assert aa['combo_cpu_ns']==a['combo_cpu_ns']==800
    assert aa['drop_wall_ns']==a['drop_wall_ns']==17
    t=c.STRESS[0]
    for b,(x,y) in enumerate(zip((100,200,300,400),(110,224,315,520))):
        fill(deep,t,b,old,w=x,cpu=80)
        fill(deep,t,b,new,w=y,cpu=80)
    ans=s.combine(deep)
    case=ans['by_tape'][t]
    assert case['ratio_of_arm_medians']['wall']['exact']=='539/500'
    assert case['median_of_paired_ratios']['wall']['exact']=='111/100'
    assert ans['gate']['stress_per_tape_wall_arm_median_ratio_le_1_10'][t] is True
    for b in c.BLOCKS: fill(deep,t,b,new,w=600,cpu=80)
    assert s.combine(deep)['gate']['stress_per_tape_wall_arm_median_ratio_le_1_10'][t] is False
    deep=deepcopy(base)
    t=c.TYPICAL[0]
    for b,(x,y) in enumerate(zip((100,200,300,400),(110,224,280,420))):
        fill(deep,t,b,old,w=x,cpu=80)
        fill(deep,t,b,new,w=y,cpu=80)
    ans=s.combine(deep)
    assert ans['gate']['typical_wall_le_0_97'] is True
    assert ans['gate']['typical_per_tape_paired_median_wall_le_1'][t] is False
    deep.pop(('query',2,t,new))
    reject(lambda:s.combine(deep))
    b={'phase':'build','repetitions':2}
    q={'phase':'query','repetitions':2,'queries_per_pass':1000}
    assert c.actual_stdout(b'0\t10\t11\t1\t2\n1\t20\t21\t3\t4\n',b)[1][2]==21
    reject(lambda:c.actual_stdout(b'1\t10\t11\t1\t2\n1\t20\t21\t3\t4\n',b))
    reject(lambda:c.actual_stdout(b'0\t10\t11\t1\t2\n',b))
    assert c.actual_stdout(b'2\t2000\t5000\t3000\n',q)==(2,2000,5000,3000)
    reject(lambda:c.actual_stdout(b'2\t1000\t5000\t3000\n',q))
    reject(lambda:c.actual_stdout(b'2\t2000\t5000\t3000',q))
    print(json.dumps({
        'scope':'pure arithmetic toy; only fictional numbers; not a performance measurement',
        'passed':['3% inclusive boundary','CPU strict','query exact count normalization',
                  'drop ignored','stress median interpretations disagree',
                  'typical paired vs pooled/summed','missing decision blocked','raw output malformed rejects'],
        'toy_stress_ratio_of_arm_medians':'539/500',
        'toy_stress_median_of_paired_ratios':'111/100',
        'all_required_slots':96},sort_keys=True,indent=2))

if __name__=='__main__': main()
