#!/usr/bin/env python3
"""Guarded fixed-development comparison; intentionally not an official benchmark."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import resource
import signal
import subprocess
import sys

Q=19
CAP=20
CASES=('20-1','20-2','21-0','21-1','21-2')
ARMS=('baseline','static17','w16-exact','w16-pair')
CPU_CAP=dict(zip(ARMS,(2,5,15,15),strict=True))
KNOWN_SHA=Path(__file__).resolve().parents[1]/'results'/'known-five-input-tape-sha256.txt'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def require(x,msg):
    if not x:raise ValueError(msg)

def tparse(path):
    a=path.read_text().splitlines();head=tuple(map(int,a[0].split()))
    def row(x):
        parts=x.split()
        if parts[0]=='P':
            require(len(parts)==2,'pure arity')
            result=int(parts[1]);require(0<=result<head[1],'pure colour')
            return result
        m=tuple(map(int,parts[1:]))
        require(parts[0]=='M' and len(m)==head[1] and sum(m)==Q and min(m)>=0
                and 2<=sum(w>0 for w in m)<=3,'mix arity/quantity')
        return m
    return head,[row(x) for x in a[1:]]

def colours(path,k,h):
    a=path.read_text().splitlines()
    def split(x):
        l,_,r=x.partition('.')
        require(l in ('0','1') and len(r)<=5,'decimal format')
        u=int(l)*100000+int(r.ljust(5,'0'))
        require(0<=u<=100000,'decimal range');return u
    n,k0,h0,T,D=map(int,a[0].split())
    require((20,k,h)==(n,k0,h0) and len(a)==k+h+1,'picture counts')
    raw=[tuple(map(split,x.split())) for x in a[1:]]
    require(all(len(v)==3 for v in raw),'dimension')
    return raw[:k],raw[k:],T,D

def arr(row,k):
    return (0,)*k if isinstance(row,int) else row

def moment(raw,row):
    if isinstance(row,int):return tuple(Q*y for y in raw[row])
    return tuple(sum(a*raw[c][d] for c,a in enumerate(row)) for d in range(3))

def step(raw,g,row,r):
    b=list(r);fill=[];dry=[];chunks=0
    if not isinstance(row,int):
        for c,a in enumerate(row):
            if not a:continue
            z=b[c]
            if z<a:fill.append(c);b[c]+=Q
            chunks+=1+int(0<z<a)
            b[c]-=a
            if z>0 and b[c]==0:dry.append(c)
    require(all(0<=v<Q for v in b),'audit residue bound')
    live=sum(x>0 for x in r)
    sq=sum((a-Q*y)**2 for a,y in zip(moment(raw,row),g,strict=True))
    return dict(pure=row if isinstance(row,int) else -1,units=list(arr(row,len(raw))),
                squared_raw=sq,live=live,peak=live+len(fill),new_mix_fills=fill,dry_now=dry,
                r_before=list(r),r_after=b,chunks=chunks)

def ledger(raw,goals,tape,D,T):
    k,h=len(raw),len(tape)
    rows=[];r=[0]*k;mix=[0]*k;direct=[0]*k;used=[0]*k
    for g,a in zip(goals,tape,strict=True):
        s=step(raw,g,a,r);r=s['r_after']; rows.append(s)
        for c in s['new_mix_fills']:mix[c]+=1
        if isinstance(a,int):direct[a]+=1
        else:
            for c,w in enumerate(a):used[c]+=w
    vm=sum(mix);v=vm+sum(direct);f=sum(x//Q for x in used)
    require(all(Q*m-u==x for m,u,x in zip(mix,used,r,strict=True)),'audit mass balance')
    cs=sum(x['chunks'] for x in rows); O=h+v+max(0,vm-CAP)+2*cs-f
    e=math.fsum(math.sqrt(a['squared_raw']) for a in rows)/(10*Q)
    m=dict(P=max(x['peak'] for x in rows),overflow_rows=sum(x['peak']>CAP for x in rows),
           first_overflow=next((i for i,x in enumerate(rows) if x['peak']>CAP),None),
           V=v,Vm=vm,V_minus_H=v-h,F=f,O_at_cap=O,T_margin=T-O,chunks=cs,material=D*(v-h),
           lane_remaining=r,mix_fills_by_color=mix,pure_fills_by_color=direct,mix_units_by_color=used)
    return rows,m,e

def metrics_match(reported,top,e,h,D):
    require(all(reported[k]==v for k,v in top.items()),'independent material/peak/action ledger differs')
    require(math.isclose(reported['error_points'],e,rel_tol=5e-12,abs_tol=5e-10),'independent error differs')
    proxy=1+D*(top['V']-h)+math.floor(e+0.5)
    if reported['math_cost_not_official']!=proxy:
        require(abs((e%1)-0.5)<5e-8 and abs(reported['math_cost_not_official']-proxy)==1,'wrong cost round')
        return 'round_near_half'
    return 'equals'

def from_row(a):
    return a['pure'] if a['pure']>=0 else tuple(a['units'])

def audit(z,src,tfile,out):
    head,tape=tparse(tfile);q,k,h,T,D=head
    raw,goals,T0,D0=colours(src,k,h)
    require((q,h,T,D)==(Q,len(tape),T0,D0) and z['capacity']==CAP,'metadata')
    rows,prior,ei=ledger(raw,goals,tape,D,T)
    metrics_match(z['old'],prior,ei,h,D)
    arm=z['arm']; exact=arm=='w16-exact'; estimated=tape.copy()
    for E in z.get('bands',[]):
        patch=E['chosen_rows']
        if not patch:continue
        chosen=[v for v in E['attempts'] if v['chosen']]
        require(len(chosen)==1,'one accepted proposal')
        cfg=chosen[0]['proposal'];l,r=cfg['window']
        require([a['t'] for a in patch]==list(range(l,r)),'full ordered window rows')
        rem=rows[l]['r_before']; end_before=rows[r-1]['r_after']
        du=[0]*k;err=[]
        for a in patch:
            t=a['t']; old=rows[t]; x=from_row(a['new'])
            new=step(raw,goals[t],x,rem); rem=new['r_after']
            require(all(old[b]==v for b,v in a['old'].items()) and all(new[b]==v for b,v in a['new'].items()),
                    'independent window step differs')
            delta=(math.sqrt(new['squared_raw'])-math.sqrt(old['squared_raw']))/(10*Q)
            err.append(delta)
            require(math.isclose(a['delta_error_points'],delta,rel_tol=5e-12,abs_tol=5e-10),'independent row error')
            require(new['peak']<=CAP and new['pure']==old['pure'],'accepted row not feasible')
            for c,at in cfg['pause_anchors']:
                if t==at:require(0<new['r_before'][c]==new['units'][c] and new['r_after'][c]==0,'did not dry')
                if at<t<cfg['band'][1]:require(new['r_before'][c]==0 and new['units'][c]==0,'illegal pause')
            for c,(a0,a1) in enumerate(zip(old['units'],new['units'],strict=True)):du[c]+=a1-a0
            estimated[t]=x;rows[t]=new
        require(rem==end_before and all(x%Q==0 for x in du),'mod endpoint')
        if exact:require(not any(du),'exact units')
        require(math.isclose(chosen[0]['delta_error_points'],math.fsum(err),rel_tol=5e-12,abs_tol=5e-10),
                'independent picked-window error')
    if out.exists():
        nh,got=tparse(out);require(nh==head and len(got)==h,'out header')
        if arm!='static17':require(got==estimated,'out not equal to audited accepted windows')
        estimated=got
    else:
        require(arm!='static17','static17 missing in scope with supported T')
    _,last,e=ledger(raw,goals,estimated,D,T)
    rounding=metrics_match(z['result'],last,e,h,D)
    require(last['overflow_rows']==0 and last['T_margin']>=0 if out.exists() else
            last['overflow_rows']>0 or last['T_margin']<0,'export guard')
    if arm.startswith('w16-'):
        require(last['lane_remaining']==prior['lane_remaining'] and last['V']==prior['V'],'whole run conservation')
        if exact:require(last['mix_fills_by_color']==prior['mix_fills_by_color'] and
            last['mix_units_by_color']==prior['mix_units_by_color'],'exact material')
    if arm=='static17':
        omitted=set(z['omitted'])
        require(not any(omitted.intersection(c for c,w in enumerate(a) if w)
                        for a in estimated if not isinstance(a,int)),'static palette unapproved colour')
    return rounding

def first_event_core(z):
    if not z['bands']:return {},[],None
    a=z['bands'][0]
    keys=('window','band','original_right','max_deficit','eligible_colours','lanes_lower_bound_rejects',
          'restore_unit_lower_bound_rejects','proposal_count','not_run_trial_cap')
    rec=tuple(w['proposal'] for w in a['attempts'])
    return {k:a[k] for k in keys},rec,next((p for p in a['attempts'] if p['chosen']),None)

def cap_cpu(n):
    def apply():resource.setrlimit(resource.RLIMIT_CPU,(n,n))
    return apply

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--enable-known-five',action='store_true')
    ap.add_argument('--fixed-root',required=True,type=Path)
    ap.add_argument('--binary',required=True,type=Path)
    ap.add_argument('--expected-binary-sha256',required=True)
    ap.add_argument('--out',required=True,type=Path)
    a=ap.parse_args()
    if not a.enable_known_five:
        ap.error('Prepared; explicitly approved future run needs --enable-known-five. No case was read.')
    fixed=a.fixed_root.resolve(strict=True); exe=a.binary.resolve(strict=True); root=a.out.resolve()
    if root==fixed or fixed in root.parents or root in fixed.parents:
        ap.error('output must be outside fixed-root and not its ancestor')
    if sha(exe)!=a.expected_binary_sha256:ap.error('frozen binary SHA differs')
    known=dict((name,x) for x,name in (z.split(maxsplit=1) for z in KNOWN_SHA.read_text().splitlines()))
    for case in CASES:
        for part in ('input.txt','tape.txt'):
            n=f'measured/{case}/{part}';p=fixed/n
            if fixed not in p.resolve(strict=True).parents or sha(p)!=known.get(n):
                ap.error(f'fixed case hash differs: {n}')
    root.mkdir(exist_ok=False)
    meta=dict(cases=CASES,arms=ARMS,cpu_limit_seconds=CPU_CAP,expected_binary_sha256=a.expected_binary_sha256,
              known_input_tape_sha256=known,scope='development only; not official, timing, or a holdout')
    (root/'metadata.json').write_text(json.dumps(meta,indent=2)+'\n')
    rows=[]; first_records={}; failures=0
    for case in CASES:
        td=fixed/'measured'/case; originals=(td/'input.txt',td/'tape.txt');j_by_arm={}
        for arm in ARMS:
            d=root/case/arm;d.mkdir(parents=True)
            j=d/'report.json';tape=d/'tape.txt';base=dict(case=case,arm=arm)
            run_cpu=CPU_CAP[arm]
            with (d/'stdout.raw').open('wb') as out,(d/'stderr.raw').open('wb') as err:
                args=[exe,arm,*originals,'--report',j,'--out',tape,'--allow-known-development']
                try:
                    r=subprocess.run(args,check=False,stdout=out,stderr=err,
                                     preexec_fn=cap_cpu(run_cpu),timeout=4*run_cpu+10)
                    code=r.returncode;child='ok' if not code else (
                        'resource_termination' if code in (-signal.SIGXCPU,-signal.SIGKILL) else 'child_error')
                except subprocess.TimeoutExpired:
                    code=None;child='wrapper_wall_guard'
            base.update(return_code=code,child=child)
            try:
                require(child=='ok',child)
                z=json.loads(j.read_text());v=z['result']
                require(tape.exists()==z['tape_model_feasible']==z['emitted_tape'],'feasible output mismatch')
                rnd=audit(z,*originals,tape)
                b=z.get('bands',[])
                base.update(status=z['status'],full_band_patches=sum(bool(t['chosen_rows']) for t in b),
                    first_remaining_band=(b[-1]['band'] if b and v['overflow_rows'] else ''),
                    P=v['P'],overflow_rows=v['overflow_rows'],first_overflow=v['first_overflow'],
                    O_at_20=v['O_at_cap'],T_margin=v['T_margin'],V_minus_H=v['V_minus_H'],material=v['material'],
                    error_points=v['error_points'],absolute_proxy=v['math_cost_not_official'],independent_rounding=rnd,
                    json_sha256=sha(j),tape_sha256=sha(tape) if tape.exists() else '',
                    model_feasible=z['tape_model_feasible'])
                j_by_arm[arm]=z
            except (OSError,ValueError,KeyError,TypeError) as exc:
                failures+=1;base.update(status='incomplete_or_audit_failure',details=str(exc))
            rows.append(base)
        match={'status':'incomplete','same_first_proposals':None}
        if {'w16-exact','w16-pair'}<=j_by_arm.keys():
            e,ep,ee=first_event_core(j_by_arm['w16-exact']); m,mp,me=first_event_core(j_by_arm['w16-pair'])
            equal=(e,ep)==(m,mp)
            inclusion=ee is None or (me is not None and
                (me['delta_error_points']<=ee['delta_error_points'] or
                 math.isclose(me['delta_error_points'],ee['delta_error_points'],abs_tol=5e-10,rel_tol=5e-12)))
            match=dict(status='ok' if equal and inclusion else 'audit_failure',same_first_proposals=equal,
                       inclusion=inclusion,window=e,attempted_proposals=len(ep),
                       chosen_exact=ee,chosen_mod=me)
            failures+=match['status']!='ok'
        first_records[case]=match
    with (root/'summary.csv').open('w',newline='') as f:
        names=list(dict.fromkeys(k for r in rows for k in r))
        w=csv.DictWriter(f,names);w.writeheader();w.writerows(rows)
    (root/'first-band-compare.json').write_text(json.dumps(first_records,indent=2)+'\n')
    return 2 if failures else 0

if __name__=='__main__':
    sys.exit(main())
