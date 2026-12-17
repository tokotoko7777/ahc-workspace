#!/usr/bin/env python3
"""Readback of completed W16 development and static17 legality-only results. Runs no solvers."""
import argparse
from collections import Counter
import csv
import decimal as D
import hashlib
import json
from pathlib import Path
import re

CASES=('20-1','20-2','21-0','21-1','21-2')
ARMS=('baseline','static17','w16-exact','w16-pair')

def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def j(p):return json.loads(p.read_text())
def dec(x):return D.Decimal(str(x))

def stats(z):
    e=z['bands'][-1]
    f=Counter(t['status'] for t in e['attempts'])
    stages=Counter(t['fail_at'] for t in e['attempts'])
    count=Counter()
    for a in e['attempts']:count.update(a['stats'])
    return dict(status=e['status'],band=e['band'],window=e['window'],right_before_clip=e['original_right'],
                remaining=e['remaining_overflow_rows'],eligible=e['eligible_colours'],
                outside_lower_bound=e['lanes_lower_bound_rejects'],right_unit_lower_bound=e['restore_unit_lower_bound_rejects'],
                proposals=e['proposal_count'],not_run_limit=e['not_run_trial_cap'],
                local_status=dict(f),failed_row=dict(stages),prunes=dict(count))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('w16',type=Path);p.add_argument('official',type=Path)
    a=p.parse_args()
    z=a.w16/'actual';y=a.official/'actual';f=j(z/'first-band-compare.json')
    with (z/'summary.csv').open()as x:r=list(csv.DictReader(x))
    with (y/'static17-replay.csv').open()as x:v=list(csv.DictReader(x))
    assert [(w['case'],w['arm']) for w in r]==[(c,a)for c in CASES for a in ARMS]
    assert [w['case'] for w in v]==list(CASES)
    whole=Counter();sums=Counter();by={}
    for i,c in enumerate(CASES):
        ex={}
        for arm,k in zip(ARMS,range(i*4,i*4+4),strict=True):
            w=r[k];path=z/c/arm;frozen=path/'report.json';x=j(frozen)
            assert sha(frozen)==w['json_sha256'] and w['return_code']=='0' and w['child']=='ok'
            assert (path/'stdout.raw').stat().st_size==(path/'stderr.raw').stat().st_size==0
            out=path/'tape.txt';assert out.exists()==(arm=='static17')==x['tape_model_feasible']
            if out.exists():assert sha(out)==w['tape_sha256']
            ex[arm]=x
            whole[arm+'_feasible']+=x['tape_model_feasible']
            whole[arm+'_patches']+=int(w['full_band_patches'])
        w=v[i];d=y/c
        assert w['status']=='official+independent' and sha(d/'pool20.out')==w['output_sha256']
        rj=j(d/'integer.stdout');raw=(d/'official.stdout').read_bytes()
        off=int(re.fullmatch(rb'Score = ([0-9]+)\s*',raw)[1])
        assert int(w['absolute_official_score'])==off==rj['score_math_estimate']
        assert not any((d/(k+'.stderr')).stat().st_size for k in ('official','integer'))
        assert int(w['colour_error_rounded'])+int(w['material'])+1==off
        base,ctl=ex['baseline']['result'],ex['static17']['result']
        strict,mod=ex['w16-exact'],ex['w16-pair']
        assert rj['O']==ctl['O_at_cap']==int(w['O']) and ctl['material']==int(w['material'])
        assert rj['H']==1000 and ctl['P']==20 and rj['V']==ctl['V']
        assert f[c]['status']=='ok' and f[c]['same_first_proposals'] and f[c]['inclusion']
        whole['official_independent_agree']+=1
        for it in (('A_official_total',off),('A_material_total',ctl['material']),
                   ('A_rounded_colour_E',int(w['colour_error_rounded'])),('A_unrounded_E',dec(ctl['error_points'])),
                   ('R_unrounded_colour_E_not_official',dec(base['error_points'])),
                   ('R_material_not_official',base['material']),
                   ('R_math_proxy_not_official',base['math_cost_not_official'])):
            sums[it[0]]+=it[1]
        by[c]=dict(A_q19_P20_official=off,A_material=ctl['material'],A_E_points=ctl['error_points'],
                   A_E_round=int(w['colour_error_rounded']),A_turns=int(w['O']),A_turn_margin=int(w['turn_margin']),
                   R_original_error_points=base['error_points'],R_original_material=base['material'],
                   R_P=base['P'],R_overflow=base['overflow_rows'],original_math_reference_not_legal=base['math_cost_not_official'],
                   first_same_proposal_count=f[c]['attempted_proposals'],exact_final=stats(strict),mod_final=stats(mod),
                   mod_partial_e=mod['result']['error_points']-base['error_points'])
    base=sums['R_unrounded_colour_E_not_official']
    sums['A_colour_E_delta_vs_infeasible_R_pct']=100*(sums['A_unrounded_E']-base)/base
    assert len(r)==20 and whole['official_independent_agree']==5
    out=dict(scope='five known development cases; A only official, no ranking or timing comparison',
             experiment_lock=(a.w16/'lock.log').read_text().splitlines(),
             replay_lock=(a.official/'lock.log').read_text().splitlines(),
             counts=whole,totals={k:float(v)if isinstance(v,D.Decimal)else v for k,v in sums.items()},
             cases=by)
    print(json.dumps(out,indent=2))
if __name__=='__main__':main()
