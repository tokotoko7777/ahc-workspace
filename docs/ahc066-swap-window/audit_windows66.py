#!/usr/bin/env python3
"""Read-only mechanism audit of saved fixed outputs. No new solution or scoring."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import runpy

FIELDS=("windows","feasible_natural","feasible_reverse","same_key_direct_old","same_exp_direct_old",
        "same_key_swap_direct","exp_saving_same_keys","strict_swap_key","chosen_swap_hand",
        "chosen_swap_release","direct_full_local_budgets","both_caps_at_swap","keys_cap_at_swap",
        "exp_cap_at_swap","hits_at_press_boundary","hits_only_inside_macro","never_hits","macro_plays",
        "macro_primitives","all_primitives","direct_states","exchange_states","direct_transitions",
        "exchange_transitions")

def move(world,pos,d,c):
    n=world.n
    if c=="R":return pos,(d+1)%4
    if c=="L":return pos,(d-1)%4
    assert c=="F"
    y,x=divmod(pos,n)
    if d==0 and x+1<n and world.vertical[y][x]=='0':pos+=1
    if d==1 and y+1<n and world.horiz[y][x]=='0':pos+=n
    if d==2 and x and world.vertical[y][x-1]=='0':pos-=1
    if d==3 and y and world.horiz[y-1][x]=='0':pos-=n
    return pos,d

def read_run(runner,root,logfile):
    api=runpy.run_path(str(runner))
    for row in map(json.loads,logfile.read_text().splitlines()):
        name=row['base'];idx=row['case']
        w=api['read_world']((root/'in'/f'{idx}.txt').read_bytes())
        frozen=(root/f'{name}.captured.out').read_bytes()
        old=api['cmds'](frozen)
        initial,sweeps,complete=api['simulate'](w,old)
        assert complete==w.m
        assert hashlib.sha256(w.text).hexdigest()==row['input_sha']
        pix,mode,nposs=api['windows'](w,old,initial,sweeps)
        assert len(pix)==row['windows']==len(row['local']) and mode==row['status'] and nposs==row['possible']
        assert all(hashlib.sha256((root/f'{name}.{a}.out').read_bytes()).hexdigest()==s['sha256'] for a,s in row['results'].items())
        count=Counter({k:0 for k in FIELDS})
        wd=set();mindist=[];details=[]
        count['windows']=len(pix)
        for q,d in zip(pix,row['local']):
            a,b=d['direct']
            z=d['swap']
            cap=tuple(q[-3:-1])
            assert all(q._asdict()[k]==d['group'][k] or (k=='cells' and list(q.cells)==d['group'][k])
                       for k in q._fields)
            delta=(z['keys'],z['expanded'])
            fits=[(j['keys'],j['expanded']) for j in (a,b) if j['keys']>=0]
            assert fits
            ordinary=min(fits)
            count['feasible_natural']+=a['keys']>=0
            count['feasible_reverse']+=b['keys']>=0
            count['same_key_direct_old']+=ordinary[0]==cap[0]
            count['same_exp_direct_old']+=ordinary[1]==cap[1]
            count['direct_full_local_budgets']+=ordinary==cap
            count['same_key_swap_direct']+=delta[0]==ordinary[0]
            count['exp_saving_same_keys']+=delta[0]==ordinary[0] and delta[1]<ordinary[1]
            count['strict_swap_key']+=delta[0]<ordinary[0]
            count['keys_cap_at_swap']+=delta[0]==cap[0]
            count['exp_cap_at_swap']+=delta[1]==cap[1]
            count['both_caps_at_swap']+=delta==cap
            count['chosen_swap_hand']+=d['use']['hand_to_occupied']>0
            count['chosen_swap_release']+=d['use']['temporary_releases']>0
            count['direct_states']+=a['visited']+b['visited']
            count['exchange_states']+=z['visited']
            count['direct_transitions']+=a['transitions']+b['transitions']
            count['exchange_transitions']+=z['transitions']
            # Observational exposure only: does the old first carry pass the second pickup?
            # Crossing inside a P does not itself provide a printed-command boundary.
            wd.add(q.macro)
            goal=q.cells[1]
            ys,xs=divmod(goal,w.n)
            nearest=10**9; hit_press=hit_inner=False
            for j in range(q.lo,q.hi):
                c=old[j];snap=initial[j]
                p=snap.xy;h=snap.direct
                if c=='P':count['macro_plays']+=1
                extra=len(q.macro) if c=='P' else 1
                count['all_primitives']+=extra
                if c=='P':count['macro_primitives']+=extra
                if snap.held!=q.ballA:continue
                yy,xx=divmod(p,w.n);nearest=min(nearest,abs(yy-ys)+abs(xx-xs))
                hit_press|=p==goal
                if c=='S':continue
                W=q.macro if c=='P' else c
                for loc,a0 in enumerate(W):
                    p,h=move(w,p,h,a0)
                    if c=='P' and loc<len(W)-1 and p==goal:hit_inner=True
                    yy,xx=divmod(p,w.n);nearest=min(nearest,abs(yy-ys)+abs(xx-xs))
                hit_press|=p==goal
            assert nearest<10**9
            count['hits_at_press_boundary']+=hit_press
            count['hits_only_inside_macro']+=not hit_press and hit_inner
            count['never_hits']+=not(hit_press or hit_inner)
            mindist.append(nearest)
            details.append(dict(lo=q.lo,hi=q.hi,ordered_delivery=[q.ballA,q.ballB], macro=q.macro,
                      keys=q.keys,expanded=q.expanded, min_manhattan_to_second_pickup=nearest,
                      printed_contact=hit_press,hidden_in_p_contact=hit_inner,
                      direct_order_values=[(a['keys'],a['expanded']),(b['keys'],b['expanded'])],swap=delta))
        yield dict(case=idx,version=name.split('.',1)[1],input_sha=row['input_sha'],outcome=row['results'],
                   macro=sorted(wd),active_macros=len(wd),whole_unused_expanded=w.T-row['results']['old']['expand'],
                   diagnostic=dict(count),distance=dict(Counter(mindist)),window_details=details)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('runner',type=Path)
    p.add_argument('root',type=Path)
    p.add_argument('ledger',type=Path,nargs='+')
    a=p.parse_args()
    for file in a.ledger:
        for d in read_run(a.runner,a.root,file):
            print(json.dumps(d))
