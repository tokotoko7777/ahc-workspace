#!/usr/bin/env python3
"""Read-only arithmetic/Evidence audit of the completed known-five palette records."""
import argparse
from collections import Counter
import csv
import hashlib
import json
from pathlib import Path
import re

CASES=('20-1','20-2','21-0','21-1','21-2')
MODES=('per-mask','unique-tapes')

def rows(path):
    with path.open() as f:return list(csv.DictReader(f))

def j(path):return json.loads(path.read_text())

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def score(path):
    return int(re.fullmatch(rb'Score = ([0-9]+)\s*',path.read_bytes())[1])

def official_delta(key,vals):
    a,b=vals
    return {key+'_A':a,key+'_B':b,key+'_delta_B_minus_A':b-a}

def main():
    p=argparse.ArgumentParser()
    p.add_argument('raw',type=Path)
    p.add_argument('case_lock',type=Path)
    p.add_argument('A_lock',type=Path)
    a=p.parse_args()
    root=a.raw/'actual'
    r=rows(root/'summary.csv')
    ids=rows(a.case_lock)
    baselines=rows(a.A_lock)
    assert all(tuple(x['case']for x in v)==CASES for v in (r,ids,baselines))
    by={};totals=Counter();work=Counter();maxv=0;official_gains=[]
    for x,pin,A0 in zip(r,ids,baselines,strict=True):
        n=x['case'];here=root/n;status=j(here/'case-result.json')
        assert x['status']==status['status']=='verified_paired' and status['fixed_work_fields_equal']
        expected_A=int(pin['absolute_official_score'])
        assert expected_A==int(A0['absolute_official_score'])==status['A_official']
        f,g=[j(here/m/'report.json')for m in MODES]
        for lab in ('selection','masks','tape_groups','unique_complete_tapes','total_mask_count'):
            assert f[lab]==g[lab]
        assert len(f['masks'])==int(x['mask_total'])==(171 if f['K']==19 else 1140)
        for mode in MODES:
            assert j(here/mode/'solver.status.json')['status']=='ok'
            assert sha(here/mode/'A-reconstructed.tape')==pin['A_static17_tape_sha256']==x['A_tape_sha256']
            assert sha(here/mode/'B-nearest-material.tape')==x['B_tape_sha256']==status['B_tape_sha256']
        for lab in ('queries','kd_leaf_checks','material_tapes_replayed','unit_additions','assigned_representative_groups_sum'):
            assert f['work'][lab]==g['work'][lab]
            work[lab]+=f['work'][lab]
        assert f['unique_complete_tapes']==len(f['masks'])
        work['all_mask_material_values']+=len(f['masks'])
        for m in f['masks']:
            q=19
            u=m['mixed_units']; state=m['terminal_r']
            assert state==[(-z)%q for z in u]
            vm=sum((z+q-1)//q for z in u)
            v=vm+m['pure']
            assert v==m['V'] and vm==m['Vm'] and sum(state)==q*(v-f['H'])
            material=f['D']*(v-f['H'])
            turns=f['H']+v+max(0,vm-20)+2*m['chunks']-sum(z//q for z in u)
            assert material==m['material'] and turns==m['O_at_20'] and m['P']<=20
            assert m['abs_low']==m['abs_high']==1+material+m['colour_rounded_low']
        ix=f['selection'];A=f['masks'][ix['A_fixed_frequency']];B=f['masks'][ix['material_feasible']]
        C=f['masks'][ix['colours_rounded_feasible']]
        b=here/'B-physical'
        assert sha(b/'pool20.out')==x['board_sha256']==status['board_sha256']
        off=score(b/'official.stdout')
        check=j(b/'integer.stdout');plan=j(b/'render.stdout')
        assert int(x['A_official'])==A['abs_low']==expected_A
        assert int(x['B_official'])==off==B['abs_low']==check['score_math_estimate']>0
        assert (check['V'],check['O'],check['H'],check['ending_q_units'])==(B['V'],B['O_at_20'],1000,sum(B['terminal_r']))
        assert plan['peak']==20 and check['O']<=plan['T']
        for phase in ('render','integer','official'):
            assert j(b/(phase+'.status.json'))['status']=='ok'
        by[n]=dict(K=f['K'],D=f['D'],T=f['T'],P=B['P'],mask_choices=len(f['masks']),unique_tapes=f['unique_complete_tapes'],
                   official_A=expected_A,official_B=off,official_gain=expected_A-off,
                   A_V=A['V'],B_V=B['V'],A_O=A['O_at_20'],B_O=B['O_at_20'],B_turn_margin=plan['T']-B['O_at_20'],
                   A_omitted=A['banned'],B_omitted=B['banned'],C_omitted=C['banned'],
                   A_rounded_colour=A['colour_rounded_low'],B_rounded_colour=B['colour_rounded_low'],
                   A_material=A['material'],B_material=B['material'],A_E_float=float(x['A_colour_float']),
                   B_E_float=check['error_sum']*10000,C_no_official_math_abs=C['abs_low'],
                   C_no_official_colour=C['colour_rounded_low'],C_no_official_material=C['material'])
        maxv=max(maxv,expected_A-off);official_gains.append(expected_A-off)
        totals.update({k:v for k,v in by[n].items()if k in (
            'official_A','official_B','official_gain','A_V','B_V','A_O','B_O','A_rounded_colour','B_rounded_colour',
            'A_material','B_material','C_no_official_math_abs','C_no_official_colour','C_no_official_material')})
    assert sum(official_gains)==totals['official_gain']>0 and min(official_gains)>0
    winners=[n for n,r in by.items() if r['official_gain']==maxv]
    left_A=totals['official_A']-by[winners[0]]['official_A']
    ans=dict(scope='fixed known five only for development; A/B absolute official and independent, C mathematical only',
             release_evidence=(a.raw/'lock.log').read_text().splitlines(),
             cases=by,counts=dict(paired=5,strict_wins=5,ties=0,losses=0,physical_judges_equal=5),
             totals=totals,colour_change_B_minus_A=totals['B_rounded_colour']-totals['A_rounded_colour'],
             material_change_B_minus_A=totals['B_material']-totals['A_material'],
             relative_change_B_minus_A=100*(totals['official_B']-totals['official_A'])/totals['official_A'],
             largest_gain=maxv,largest_gain_case=winners[0],gain_leaving_out_largest=totals['official_gain']-maxv,
             relative_gain_leaving_out_largest=100*(totals['official_gain']-maxv)/left_A,
             per_single_mathematical_mode_work=work,grouping_work_saved_for_known_five=0)
    print(json.dumps(ans,indent=2))
if __name__=='__main__':main()
