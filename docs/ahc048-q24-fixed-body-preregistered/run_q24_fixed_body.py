#!/usr/bin/env python3
"""Unseen q24 fixed-body study, metadata first; requires a scheduled parent slot."""
import argparse
import csv
from collections import Counter
from fractions import Fraction
import hashlib
import json
import math
import os
from pathlib import Path
import re
import statistics
import subprocess
import time
import traceback

HERE=Path(__file__).resolve().parent
BASE=0xa0482012c0192415
GOLD=0x9e3779b97f4a7c15
MASK=(1<<64)-1
NMAIN,NSIDE=16,4
KEYS=('q19-prefix15','q24-full15','q19-native20')
PREV_Q19_SHA='e07792d53caacd5861fd332d6d2df2af40b2f1d241933671b2ecc414d39e83f6'

def seed(i):
    z=(BASE+GOLD*(i+1))&MASK
    z=((z^(z>>30))*0xbf58476d1ce4e5b9)&MASK
    z=((z^(z>>27))*0x94d049bb133111eb)&MASK
    return z^(z>>31)

def sha(x):return hashlib.sha256(x).hexdigest()
def dump(p,x):put(p,(json.dumps(x,indent=2,ensure_ascii=False)+'\n').encode())
def put(p,x):
    tmp=p.with_name('.'+p.name+'.tmp');tmp.write_bytes(x);tmp.replace(p)
def load(p):return json.loads(p.read_bytes())

def layer(K,T):
    if not(6<=K<=20 and 14000<=T<=64000):return None
    i=0 if K<=9 else 1 if K<=14 else 2
    j=int(T>=24000)
    return i,j,4 if i<2 else 2

def seed_sources(old_q19,k6,more):
    q19=old_q19/'frozen';k6=k6/'run'/'frozen'
    assert sha((q19/'manifest.json').read_bytes())==PREV_Q19_SHA
    prev=load(q19/'manifest.json')
    count=len(prev['streams'])
    # Every metadata candidate from q19, not just selected.
    items={q19/'excluded.txt':'seed-plain',k6/'excluded-seeds.txt':'seed-plain',
           k6/'all-seeds-predeclared.csv':'seed-csv',k6/'excluded-input-hashes.txt':'hashes'}
    for b in range(count):
        items[q19/f'seeds{b}.txt']='seed-plain'
        items[q19/f'meta{b}.csv']='seed-csv'
    for p in more:items[p]='seed-plain'
    member=set();seen_hash={r['input_sha256'] for r in prev['selected_entries']};proof=[]
    for f,kind in items.items():
        b=f.read_bytes()
        if kind=='seed-plain':rows=list(map(int,b.split()))
        elif kind=='seed-csv':rows=[int(x['seed']) for x in csv.DictReader(b.decode().splitlines())]
        else:
            seen_hash.update(re.findall(r'\b[0-9a-f]{64}\b',b.decode()));rows=[]
        assert all(0<=x<=MASK for x in rows)
        member.update(rows)
        proof.append(dict(label=f.name,container=f.parent.name,kind=kind,seed_rows=len(rows),sha256=sha(b)))
    assert all(int(r['seed']) in member for r in prev['selected_entries'])
    return member,seen_hash,proof

def outcomes(statusrows,cohort,expected):
    rows=[r for r in statusrows if r['cohort']==cohort]
    tab={k:dict(both=0,q19_only=0,q24_only=0,neither=0) for k in ('same_body','whole_board')}
    diff=[];whole=[];ops_delta=[];ops19=[];ops24=[];mat_delta=[]
    pairs0=Counter();bestonly=[];reason=Counter()
    for r in rows:
        b=r['arms'];A=b['q19-prefix15'].get('score');C=b['q24-full15'].get('score')
        X=b['q19-native20'].get('score')
        for name,z in b.items():reason[(name,z['status'])]+=1
        def label(x,y):return 'both' if x is not None and y is not None else 'q19_only' if x is not None else 'q24_only' if y is not None else 'neither'
        tab['same_body'][label(A,C)]+=1;tab['whole_board'][label(X,C)]+=1
        if A is not None and C is not None:
            # Native q19, if legal on the prefix, aliases the same output by design.
            assert A==X
            diff.append(Fraction(A-C,A));pairs0[(r['K_band'],r['T_band'])]+=1
            qa,qb=b['q19-prefix15'],b['q24-full15']
            ops19.append(qa['O']);ops24.append(qb['O']);ops_delta.append(qb['O']-qa['O'])
            mat_delta.append(qb['material_cost']-qa['material_cost'])
        if X is not None and C is not None:
            whole.append(Fraction(X-C,X))
            bestonly.append(Fraction(X-min(X,C),X))
    med=statistics.median(diff) if diff else Fraction(0)
    n=len(diff);wins=sum(v>0 for v in diff)
    without=sum(diff)-max(diff) if n else Fraction(0)
    gb=Counter({k:sum(v for (a,b),v in pairs0.items() if a==k) for k in (0,1,2)})
    gate=(cohort=='main' and len(rows)==expected and n>=10 and gb[0]>=2 and gb[1]>=2
          and 3*wins>=2*n and wins>=8 and med>=Fraction(2,100)
          and without>0 and min(diff)>=-Fraction(5,100))
    def envelope(a):return [min(a),statistics.median(a),max(a)] if a else None
    return dict(denominator=expected,processed=len(rows),not_inspected=expected-len(rows),**tab,
                outcome_reason_counts={f'{a}:{b}':v for (a,b),v in sorted(reason.items())},
                both_common_ops19_min_med_max=envelope(ops19),
                both_common_ops24_min_med_max=envelope(ops24),
                both_common_ops_delta24_minus19=envelope(ops_delta),
                both_common_material_cost_delta19to24=envelope(mat_delta),
                both_whole_actual_pair=dict(pairs=len(whole),wins=sum(u>0 for u in whole),
                        ties=sum(u==0 for u in whole),losses=sum(u<0 for u in whole)),
                common_pairs=n,pairs_by_band={f'{k}{t}':v for (k,t),v in sorted(pairs0.items())},
                true_q24_wins=wins,true_q24_ties=sum(v==0 for v in diff),
                true_q24_losses=sum(v<0 for v in diff),
                median_relative=float(med) if diff else None,
                max_adverse_relative=float(max(0,-min(diff))) if diff else None,
                without_best_sum=float(without) if diff else None,
                research_only_oracle_min_of_legal_arms_on_whole_pair=dict(
                    pairs=len(bestonly),mean_relative=float(sum(bestonly)/len(bestonly)) if bestonly else None),
                gate_open=gate)

class Job:
    def __init__(self,p):
        self.p=p;self.dest=p.dest.resolve();self.dest.mkdir(parents=True,exist_ok=False)
        self.f=self.dest/'frozen';self.m=self.dest/'measured'
        self.f.mkdir();self.m.mkdir()
        self.until=time.monotonic()+p.seconds
        assert len(os.sched_getaffinity(0))==1 and 0<p.seconds<=175
        self.done=[];self.phase='initializing';self.current=None;self.error=None
        self.id=None
        self.status()
    def status(self):
        dump(self.dest/'STATUS.json',dict(status=self.phase,current=self.current,error=self.error,
            manifest_sha=self.id,denominator_main=NMAIN,denominator_side=NSIDE,completed=len(self.done)))
    def call(self,args,limit,*,cwd=None,stdin=None,log):
        d=min(limit,self.until-time.monotonic())
        assert d>.1,'shared-lock cutoff'
        x=subprocess.run(list(map(str,args)),input=stdin,cwd=cwd,capture_output=True,timeout=d,check=False)
        put(log.with_suffix('.stdout'),x.stdout);put(log.with_suffix('.stderr'),x.stderr)
        if x.returncode:raise RuntimeError(f"{args[0]} returned {x.returncode}: {x.stderr[:400]!r}")
        return x.stdout
    def freeze(self):
        p=self.p;known,hashes,proof=seed_sources(p.old_q19,p.k6_wide,p.extra_exclusion)
        listing=''.join(f'{s}\n' for s in sorted(known)).encode()
        put(self.f/'excluded.txt',listing);dump(self.f/'exclusion-sources.json',proof)
        dump(self.f/'binary-shas.json',{k:sha(getattr(p,k).read_bytes()) for k in ['gen','vis','builder','replay']})
        cuts={};pro=[]
        for batch in (0,1):
            asked=[(i,seed(i)) for i in range(256*batch,256*(batch+1)) if seed(i) not in known]
            f=self.f/f'seeds{batch}.txt';put(f,''.join(f'{s}\n' for i,s in asked).encode())
            sub=self.f/f'gen{batch}'
            raw=self.call([p.gen,'-v',f,'-d',sub],14,log=self.f/f'metadata{batch}')
            put(self.f/f'meta{batch}.csv',raw)
            rows=list(csv.DictReader(raw.decode().splitlines()))
            assert len(rows)==len(asked)
            for j,(r,(i,s)) in enumerate(zip(rows,asked)):
                assert int(r['seed'])==s and r['file']==f'{j:04d}'
                K,T,D=map(int,(r['K'],r['T'],r['D']))
                d=layer(K,T)
                if d is None:continue
                k,t,quota=d;k_t=(k,t);g=cuts.setdefault(k_t,[])
                if len(g)>=quota:continue
                file=sub/f'{j:04d}.txt';inraw=file.read_bytes()
                u=sha(inraw)
                assert u not in hashes,'known input hash selected; do not refill'
                assert list(map(int,inraw.splitlines()[0].split()))==[20,K,1000,T,D]
                g.append(dict(id=f'{k}{t}-{len(g)}',cohort='main' if k<2 else 'side',
                              K_band=k,T_band=t,K=K,T=T,D=D,seed=s,index=i,
                              input_rel=str(file.relative_to(self.f)),input_sha=u))
            pro.append(dict(batch=batch,count=len(rows),meta_sha=sha(raw),seeds_sha=sha(f.read_bytes())))
            if sum(map(len,cuts.values()))==NMAIN+NSIDE:break
        chosen=[y for x in sorted(cuts) for y in cuts[x]]
        assert len({x['input_sha'] for x in chosen})==len(chosen)
        manifest=dict(denominator_main=NMAIN,denominator_side=NSIDE,exclude_count=len(known),
             exclude_sha=sha(listing),selection=chosen,meta_batches=pro,origin=hex(BASE))
        raw=(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n').encode()
        put(self.f/'manifest.json',raw);self.id=sha(raw)
        put(self.f/'manifest.sha256',f'{self.id}  manifest.json\n'.encode());self.status()
        print(f'frozen={self.id} selected={len(chosen)}/20; no results read',flush=True)
        assert len(chosen)==NMAIN+NSIDE,'fixed generator stream shortage'
        return chosen
    def one(self,row):
        p=self.p;d=self.m/row['id'];d.mkdir()
        inp=d/'input.txt';raw=(self.f/row['input_rel']).read_bytes()
        assert sha(raw)==row['input_sha'];put(inp,raw)
        tape=d/'q19.tape'
        put(tape,self.call([p.builder,'--check-first','4'],5,stdin=raw,log=d/'q19-tape'))
        output=d/'arms'
        x=self.call(['python3','-B',HERE/'q24_body_study.py','--input',inp,'--q19',tape,'--out',output],
                    7,log=d/'paired-diag')
        q=output/'q24.tape';x=json.loads(x)
        assert not x['guard_short'] and x['input_sha']==row['input_sha']
        assert (x['K'],x['T'],x['D'],x['H'])==(row['K'],row['T'],row['D'],1000)
        assert x['q19_tape_sha']==sha(tape.read_bytes()) and x['q24_tape_sha']==sha(q.read_bytes())
        proof={}
        for m in KEYS:
            a=x['arms'][m]
            if a['status']!='planned':
                proof[m]=dict(status=a['status']);continue
            if 'uses_output_of' in a:
                old=a['uses_output_of']
                assert m=='q19-native20' and old=='q19-prefix15'
                assert a['output_sha']==proof[old]['output_sha'] and a['O']==proof[old]['O']
                proof[m]=proof[old]|dict(same_output_as=old)
                continue
            sub=d/m;sub.mkdir();fn=output/(m+'.out')
            assert a['output_sha']==sha(fn.read_bytes())
            tt=tape if a['q']==19 else q
            y=json.loads(self.call([p.replay,inp,tt,fn],8,log=sub/'integer'))
            v=self.call([p.vis,inp,fn],9,cwd=sub,log=sub/'official')
            sv=re.fullmatch(rb'Score = ([0-9]+)\s*',v)
            assert sv,f'official error: {v[:300]!r}'
            score=int(sv[1]);lo,hi=a['absolute_interval']
            assert 0<lo<=score<=hi and y['score_math_estimate']==score
            assert (y['O'],y['H'],y['V'],y['ending_q_units'])==(a['O'],1000,a['V'],a['ending_q_units'])
            proof[m]=dict(status='official+integer',score=score,O=a['O'],output_sha=a['output_sha'],
                          V=y['V'],ending_q_units=a['ending_q_units'],E=a['E'],
                          material_cost=a['material_cost'])
            (sub/'vis.html').unlink(missing_ok=True)
        result=dict(row,arms=proof,ledger=x)
        dump(d/'verified.json',result)
        return result
    def run(self):
        try:
            self.phase='freeze';self.status()
            seq=self.freeze()
            self.phase='physical';self.status()
            for r in seq:
                self.current=r['id'];self.status()
                self.done.append(self.one(r));self.status()
                print(f'verified={len(self.done)}/20 {r["id"]}',flush=True)
            self.phase='complete';self.current=None
        except Exception as e:
            self.phase='inconclusive';self.error=repr(e);traceback.print_exc()
        self.status()
        dump(self.m/'summary.json',dict(status=self.phase,
             main=outcomes(self.done,'main',NMAIN),side=outcomes(self.done,'side',NSIDE)))
        return self.phase=='complete'

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for s in ('old-q19','k6-wide','dest','builder','replay','gen','vis'):
        p.add_argument('--'+s,type=Path,required=True)
    p.add_argument('--extra-exclusion',type=Path,action='append',default=[])
    p.add_argument('--seconds',type=float,default=172)
    p.add_argument('--confirmed-exclusive-release',action='store_true')
    x=p.parse_args()
    assert x.confirmed_exclusive_release,'wait for parent-approved shared lock'
    for s in ('old_q19','k6_wide','dest','builder','replay','gen','vis'):setattr(x,s,getattr(x,s).resolve())
    raise SystemExit(0 if Job(x).run() else 1)
