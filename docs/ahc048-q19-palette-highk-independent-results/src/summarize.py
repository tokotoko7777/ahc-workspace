#!/usr/bin/env python3
"""Reporting only: summarize the independent readback; no solver or judge calls."""
import argparse
from collections import Counter
import csv
from decimal import Decimal
import json
from pathlib import Path
import re

ARMS=('A','A2','B')
ROSTER='3a867c13e5519b6a6775dac732a31551e466b8a8136e874712549ce3c266f630'

def j(p):return json.loads(p.read_text())

def sums(rows,arm):
    good=[v['arms'][arm]for v in rows if v['status']=='verified']
    return dict(complete_paired=len(good),absolute=sum(a['official']for a in good),
                material=sum(a['material']for a in good),colour_rounded=sum(a['colour_rounded']for a in good),
                V=sum(a['V']for a in good),O=sum(a['O']for a in good),
                min_T_margin=min((a['T_margin']for a in good),default=None))

def pair(rows,base):
    delta=[r['absolute'][base]-r['absolute']['B']for r in rows if r['status']=='verified']
    return dict(n=len(delta),raw_gain=sum(delta),wins=sum(d>0 for d in delta),
                ties=sum(d==0 for d in delta),losses=sum(d<0 for d in delta),worst=min(delta,default=None))

def main():
    p=argparse.ArgumentParser()
    for flag in ('considered','cohort','out'):p.add_argument('--'+flag,type=Path,required=True)
    a=p.parse_args()
    r=j(a.considered);assert r['roster_sha256']==ROSTER and len(r['cases'])==36
    a.out.mkdir(exist_ok=True,parents=False)
    slots=r['cases']; by={}
    for k in (19,20):
        for d in range(3):
            z=[x for x in slots if (x['K'],x['D_band'])==(k,d)]
            assert len(z)==6
            by[f'K{k}-D{d}']=dict(coverage=Counter(x['status']for x in z),A=sums(z,'A'),A2=sums(z,'A2'),B=sums(z,'B'),
                                 B_vs_A=pair(z,'A'),B_vs_A2=pair(z,'A2'))
    out=j(a.cohort/'roster.json')
    provenance={z['id']:z for z in out['selected']}
    with (a.out/'case-summary.csv').open('w',newline='')as f:
        names=['case','batch','K','D_band','D','T','input_sha256','status','reason']
        for arm in ARMS:names.extend(arm+'_'+k for k in ('off','V','O','material','colour_round','board_sha256'))
        names+=['gain_vs_A','gain_vs_A2']
        w=csv.DictWriter(f,names);w.writeheader()
        for x in slots:
            z=provenance[x['id']]
            record=dict(case=x['id'],batch=z['batch'],K=x['K'],D_band=x['D_band'],D=x['D'],T=x['T'],
                        input_sha256=x['input_sha256'],status=x['status'],reason=x.get('reason',''))
            if x['status']=='verified':
                for name,v in x['arms'].items():
                    for k,g in ('off','official'),('V','V'),('O','O'),('material','material'),('colour_round','colour_rounded'),('board_sha256','board_sha256'):
                        record[name+'_'+k]=v[g]
                record['gain_vs_A']=record['A_off']-record['B_off']
                record['gain_vs_A2']=record['A2_off']-record['B_off']
            w.writerow(record)
    sums_all={k:sums(slots,k)for k in ARMS}
    parts={}
    for ref in ('A','A2'):
        d={k:sums_all['B'][k]-sums_all[ref][k]for k in ('absolute','material','colour_rounded','V','O')}
        assert d['absolute']==d['material']+d['colour_rounded'],'rounded decomposition'
        parts[ref]=d
    logs=(a.cohort/'phase2-monitor'/'locks.log').read_text().splitlines()
    batches={}
    for line in logs:
        m=re.fullmatch(r'BATCH (\d) (ACQUIRED_JST|RELEASED_JST) (.+)',line)
        if m:
            b,s,t=m.groups()
            batches.setdefault(b,{})[s]=t
    o=dict(known_scope='new high K quality-only 36; no runtime or standings conclusion',
           roster_sha256=r['roster_sha256'],exclusion_sha256=r['exclusion_sha256'],gate=r['result'],absolute=sums_all,
           B_minus_reference=parts,by_stratum=by,batches=batches)
    (a.out/'summary.json').write_text(json.dumps(o,indent=2)+'\n')
    print(json.dumps(dict(coverage=r['result']['coverage'],passed=r['result']['passed'],
                          absolute=sums_all,B_minus_reference=parts),indent=2))
if __name__=='__main__':main()
