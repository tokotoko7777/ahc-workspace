#!/usr/bin/env python3
"""Independent synthetic check for zero signed colour totals and the exact/mod inclusion."""
import argparse
from collections import Counter
import json
from math import isqrt
from pathlib import Path
import random
import subprocess
import sys
from tempfile import TemporaryDirectory

from mod_synthetic import (
    Q, qty, mixture, tag, moment, squared, ledger, output_files, tape_read,
    telemetry_check, replacement, comp,
)

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"src"))
from known_compare import audit

def brute(raw,goals,tape,cap,win,edit,pauses,exact):
    k=len(raw);lo,beg,end,hi=win
    original,*_=ledger(k,tape)
    need=original[hi-1]['r_after']
    total0=sum(mixture(k,x)[edit[0]] for x in tape[lo:hi])
    menus=[]
    for old in tape[lo:hi]:
        if isinstance(old,int):
            menus.append((old,));continue
        m=sum(old[i] for i in edit)
        cand=[]
        for aa in comp(m,len(edit)):
            x=list(old)
            for c,a in zip(edit,aa,strict=True):x[c]=a
            if 2<=sum(a>0 for a in x)<=3:cand.append(tuple(x))
        menus.append(cand)
    best=None; nodes=0
    def visit(t,rem,u,err,ch,path):
        nonlocal best,nodes
        if t==hi:
            if rem!=need or (exact and u!=total0):return
            key=err,ch,tuple(map(tag,path))
            if best is None or key<best[0]:best=key,path
            return
        for x in menus[t-lo]:
            nodes+=1
            a=mixture(k,x)
            if any((t==b and (rem[c]==0 or a[c]!=rem[c])) or (b<t<end and (rem[c]>0 or a[c]>0))
                   for c,b in pauses):continue
            tr,*_=ledger(k,(x,),rem);row=tr[0]
            if row['peak']>cap:continue
            n=squared(raw,goals[t],x);g=isqrt(n);assert g*g==n
            visit(t+1,row['r_after'],u+a[edit[0]],err+g,ch+row['chunks'],(*path,x))
    visit(lo,original[lo]['r_before'],0,0,0,())
    return best,nodes

def goals_as(raw,tape):
    ans=[tuple(x//Q for x in moment(raw,o))for o in tape]
    assert all(squared(raw,g,o)==0 for g,o in zip(ans,tape,strict=True))
    return ans

def first_pool(r):
    a=r['bands'][0]
    cols=('window','band','original_right','max_deficit','eligible_colours',
          'lanes_lower_bound_rejects','restore_unit_lower_bound_rejects','proposal_count','not_run_trial_cap')
    return {k:a[k] for k in cols},[w['proposal'] for w in a['attempts']]

def main():
    ap=argparse.ArgumentParser();ap.add_argument('binary',type=Path);args=ap.parse_args()
    exe=args.binary.resolve(strict=True)
    with TemporaryDirectory(prefix='q19-w16-exact-') as d:
        root=Path(d); counts=Counter(); named={}
        def run(name,arm,raw,goals,tape,cap=20,win=None,edit=None,pauses=()):
            loc=root/name;loc.mkdir()
            a,b=output_files(loc,raw,goals,tape)
            op=loc/'out.tape';rp=loc/'report.json'
            cmd=[exe,arm,a,b,'--report',rp,'--out',op,'--capacity',str(cap)]
            if win:
                note=lambda x:','.join(map(str,x))
                cmd+=['--probe-bounds',note(win),'--probe-edit',note(edit)]
                if pauses:cmd+=['--probe-pauses',note(tuple(x for a in pauses for x in a))]
            r=subprocess.run(cmd,capture_output=True,check=False,text=True);counts['cli_runs']+=1
            assert r.returncode==0 and r.stdout=='' and r.stderr=='',(r.returncode,r.stderr)
            j=json.loads(rp.read_text());assert op.exists()==j['emitted_tape']
            x=tape_read(op) if op.exists() else replacement(j,tape)
            telemetry_check(j,raw,goals,tape,x,cap)
            if cap==20 and arm.startswith('w16-'):assert audit(j,a,b,op)=='equals'
            return j,x

        k=20
        raw=[(i*1900,0,0)for i in range(k)]
        common=[qty(k,(c,1),(c+1,18))for c in range(0,18,2)]
        head=[qty(k,(0,17),(2,2)),qty(k,(18,1),(19,18))]
        tail=[qty(k,(4,1),(5,18)),qty(k,(4,17),(5,2)),qty(k,(2,18),(12,1))]
        base=[*common,*head,*tail]
        mod,better=run('mod-only-mod','w16-pair',raw,goals_as(raw,base),base)
        ex,_=run('mod-only-ex','w16-exact',raw,goals_as(raw,base),base)
        assert mod['tape_model_feasible'] and not ex['tape_model_feasible']
        assert first_pool(ex)==first_pool(mod)
        denied=next(z for z in ex['bands'][0]['attempts'] if z['proposal']['edit']==[0,2])
        assert denied['status']=='exact_total_cannot_dry_and_rejoin'
        assert denied['exact_failed_colour']==0 and denied['exact_old_units']==18 and denied['exact_needed_units']==37
        # On this pair/window, the mod witness must change the actual colour total.
        assert mod['old']['mix_units_by_color']!=mod['result']['mix_units_by_color']
        named['mod_only']=dict(first_common_proposals=len(first_pool(ex)[1]),mod_peak=mod['result']['P'],
            original_peak=mod['old']['P'],exact_result=ex['status'],
            exact_units_available=denied['exact_old_units'],exact_units_needed=denied['exact_needed_units'],
            all_r_restored=mod['old']['lane_remaining']==mod['result']['lane_remaining'])

        extra=[qty(k,(0,9),(1,10)),qty(k,(0,10),(1,9))]
        base=[*common[:2],*extra,*common[2:],*head,*tail]
        want=base.copy()
        want[2]=qty(k,(2,9),(1,10));want[3]=qty(k,(2,10),(1,9))
        want[11]=qty(k,(0,18),(2,1));want[15]=qty(k,(0,18),(12,1))
        goals=goals_as(raw,want)
        ex,ex_t=run('both-ex','w16-exact',raw,goals,base)
        mod,mod_t=run('both-mod','w16-pair',raw,goals,base)
        assert ex['tape_model_feasible'] and mod['tape_model_feasible']
        assert first_pool(ex)==first_pool(mod)
        assert ex_t==want and mod_t==want
        diag=ex['result'];prev=ex['old']
        assert diag['P']==20 and prev['P']==21 and diag['error_points']==0
        assert diag['lane_remaining']==prev['lane_remaining'] and diag['mix_units_by_color']==prev['mix_units_by_color']
        assert diag['mix_fills_by_color']==prev['mix_fills_by_color']
        d0=0;signed=[]
        for o,n in zip(base,ex_t,strict=True):
            d0+=n[0]-o[0];signed.append(d0)
        assert min(signed)==-19 and signed[-1]==0
        named['exact_witness']=dict(first_common_proposals=len(first_pool(ex)[1]),original_peak=prev['P'],
            repaired_peak=diag['P'],true_colour_error_points=diag['error_points'],minimum_signed_delta=signed[signed.index(-19)],
            colour_totals_restored=True,colour_fills_restored=True,total_V=diag['V'])

        # Vary independent cap, target, palette and pause. Keep each proof exhaustible.
        rng=random.Random(190211); cap_cases=Counter()
        for case in range(80):
            k=5;raw=[(19*rng.randrange(61),0,0) for _ in range(k)]
            edit=tuple(sorted(rng.sample(range(4),2))); tape=[]
            for t in range(7):
                if rng.randrange(7)==0:tape.append(rng.randrange(k));continue
                p=rng.sample(range(4),2);w=rng.randrange(1,7)
                if w>1 and rng.randrange(2):tape.append(qty(k,(p[0],w-1),(p[1],1),(4,Q-w)))
                else:tape.append(qty(k,(p[0],w),(4,Q-w)))
            w=(1,3,4,6);cap=2+(case//2)%5
            pauses=[] if case%3==0 else [(rng.choice(edit),rng.choice((1,2)))]
            if case%5==0:goals=goals_as(raw,tape)
            else:goals=[(rng.randrange(1150),0,0)for _ in tape]
            ans={}
            for ex in (False,True):
                key='exact' if ex else 'mod'; arm='probe-exact' if ex else 'probe'
                target,nodes=brute(raw,goals,tape,cap,w,edit,pauses,ex)
                j,new=run(f'{key}-{case}',arm,raw,goals,tape,cap=cap,win=w,edit=edit,pauses=pauses)
                yes=j['probe_found']
                assert yes==(target is not None),(case,key,j,target)
                counts[key+'_feasible']+=yes;counts[key+'_infeasible']+=not yes
                counts[key+'_brute_prefix_nodes']+=nodes;counts[key+'_trials']+=1
                if yes:
                    assert tuple(new[w[0]:w[-1]])==target[1]
                    if ex:
                        for c in ('mix_fills_by_color','mix_units_by_color','lane_remaining'):
                            assert j['old'][c]==j['result'][c],(case,c)
                if j['status']=='exact_total_cannot_dry_and_rejoin':counts['exact_material_bound_prune']+=1
                ans[key]=target
                cap_cases[str(cap)]+=1
            if ans['exact'] is not None:
                assert ans['mod'] is not None and ans['mod'][0]<=ans['exact'][0]
                counts['subset_success']+=1
            counts['mod_only_random']+=ans['mod'] is not None and ans['exact'] is None
        assert all(counts[k]>0 for k in ('exact_feasible','exact_infeasible','mod_feasible','mod_infeasible',
                                          'subset_success','exact_material_bound_prune'))
        print(json.dumps(dict(scope='synthetic only; no timing, actual data, renderer, or official scoring',
                              counts=counts,caps=cap_cases,named=named),indent=2))

if __name__=='__main__':main()
