#!/usr/bin/env python3
"""Frozen q19 geometry run; one CPU/external flock; no alternate q or retries."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
import time
import traceback

import select_pool48 as selector

HERE=Path(__file__).resolve().parent

def sha(data):return hashlib.sha256(data).hexdigest()
def dumps(data):return (json.dumps(data,indent=2,ensure_ascii=False)+'\n').encode()
def put(path,data):
    tmp=path.with_name('.'+path.name+'.tmp')
    tmp.write_bytes(data);tmp.replace(path)
def jd(p,x):put(p,dumps(x))

def ledgers(base,k6):
    # Paths below are only the authorized AHC048 sources and saved seed ledgers.
    files={
       base/'official/tools/seeds.txt':('plain',100),
       base/'run/render-formal/archive/seeds':('plain',2000),
       base/'prior/prior-seeds.txt':('plain',None),
       base/'run/k5-widegate-plan/old-exclusion-seeds.txt':('plain',None),
       base/'run/k5-widegate-plan/all-new-pool-seeds.txt':('plain',None),
       k6/'run/frozen/excluded-seeds.txt':('plain',None),
       k6/'spec/seed-ledger.csv':('csv',30),  # all generated, including not selected
       base/'run/k5-formal-probe-plan/solo.csv':('csv',9),
    }
    for p in (base/'run').rglob('seeds.txt'):files.setdefault(p,('plain',None))
    q30=k6.parent/'ahc048_k6_q30_20261217'/'run'/'fresh'/'seeds.txt'
    if q30.is_file():files[q30]=('plain',None)
    used=set();known_sha=set();src={}
    for p,(f,n) in files.items():
        body=p.read_bytes()
        if f=='plain':items=list(map(int,body.split()))
        else:
            tbl=list(csv.DictReader(body.decode().splitlines()))
            items=[int(x['seed']) for x in tbl]
            known_sha|={x['input_sha'] for x in tbl if x.get('input_sha')}
        assert all(0<=z<=selector.MASK for z in items),(p,'seed')
        if n is not None:assert len(items)==n and len(set(items))==n,(p,len(items))
        used.update(items)
        src[str(p)]=dict(rows=len(items),sha256=sha(body))
    path=k6/'run/frozen/excluded-input-hashes.txt'
    x=path.read_bytes()
    hashes=set(re.findall(r'\b[0-9a-f]{64}\b',x.decode()))
    assert hashes
    known_sha|=hashes
    sources=dict(seed_sources=src,known_hashes=len(known_sha),past_hash_source=dict(path=str(path),sha256=sha(x)))
    return used,known_sha,sources

class Runner:
    def __init__(self,a):
        self.a=a;self.base=a.base.resolve();self.k6=a.k6.resolve()
        self.dest=a.dest.resolve()
        self.deadline=time.monotonic()+a.seconds
        assert len(os.sched_getaffinity(0))==1 and 0<a.seconds<=175
        self.dest.mkdir(parents=True,exist_ok=False)
        self.f=self.dest/'frozen';self.f.mkdir()
        self.m=self.dest/'measured';self.m.mkdir()
        self.done=[];self.state=dict(status='freezing',planned_denominator=24,completed_cases=0)
        self.status()
    def status(self):
        jd(self.dest/'STATUS.json',self.state|{'completed_cases':len(self.done)})
    def call(self,cmd,cap,*,cwd=None,input=None,artifact=None):
        rem=min(cap,self.deadline-time.monotonic())
        assert rem>=0.10,'shared-lock internal deadline'
        x=subprocess.run(list(map(str,cmd)),input=input,capture_output=True,cwd=cwd,
                         timeout=rem,check=False)
        if artifact is not None:
            put(artifact.with_suffix('.stdout'),x.stdout);put(artifact.with_suffix('.stderr'),x.stderr)
        if x.returncode:
            raise RuntimeError(f"{cmd[0]} exit {x.returncode}: {x.stderr.decode(errors='replace')[:600]}")
        return x.stdout
    def freeze(self):
        used,known,sources=ledgers(self.base,self.k6)
        ex=''.join(f'{z}\n' for z in sorted(used)).encode()
        pinned=(HERE/'excludes.txt')
        if pinned.is_file():assert pinned.read_bytes()==ex,'changed excluded seed freeze'
        put(self.f/'excluded.txt',ex)
        jd(self.f/'exclusion-sources.json',sources)
        files=[]
        gen=self.base/'official/tools/target/release/gen'
        checkbins=[gen,self.base/'official/tools/target/release/vis',self.a.builder,self.a.replay]
        jd(self.f/'tool-sha.json',{str(p):sha(p.read_bytes()) for p in checkbins})
        for batch in (0,1):
            data=selector.candidates(256*batch,256*(batch+1),used)
            assert data
            seedfile=self.f/f'seeds{batch}.txt'
            put(seedfile,''.join(f'{z}\n' for _,z in data).encode())
            genes=self.f/f'gen{batch}'
            raw=self.call([gen,'-v',seedfile,'-d',genes],15,artifact=self.f/f'gen{batch}-proc')
            meta=self.f/f'meta{batch}.csv';put(meta,raw);files.append(meta)
            picked=selector.select(used,files)
            if picked['complete']:break
        sel=picked['selected']
        selected=[]
        for layer in sorted(sel):
            for j,row in enumerate(sel[layer]):
                case_id=f'{layer}-{j}'
                p=self.f/f"gen{row['batch']}"/f"{row['file_index']:04d}.txt"
                inp=p.read_bytes()
                n,k,h,T,D=map(int,inp.splitlines()[0].split());z=sha(inp)
                assert (n,h,k,T,D)==(20,1000,row['K'],row['T'],row['D'])
                # If hash collision or closed membership, never replace row.
                assert z not in known and row['seed'] not in used,'known input selected'
                selected.append(row|dict(case=case_id,layer=layer,input_sha256=z,
                                         input_relative=str(p.relative_to(self.f))))
        assert len({q['seed'] for q in selected})==len(selected)
        assert len({q['input_sha256'] for q in selected})==len(selected)
        plan=dict(picked,selected_entries=selected,exclusions_sha256=sha(ex),
                  exclusions_n=len(used),denominator=24)
        raw=dumps(plan);put(self.f/'manifest.json',raw)
        put(self.f/'manifest.sha256',f'{sha(raw)}  manifest.json\n'.encode())
        print(f'frozen manifest SHA {sha(raw)} | {len(selected)}/24; no scores yet',flush=True)
        self.state.update(manifest_sha256=sha(raw),selection_count=len(selected))
        self.status()
        assert len(selected)==24 and plan['complete'],'metadata shortage after fixed extension'
        return selected
    def one(self,row):
        root=self.m/row['case'];root.mkdir()
        raw0=(self.f/row['input_relative']).read_bytes()
        assert sha(raw0)==row['input_sha256']
        ip=root/'input.txt';put(ip,raw0)
        t=self.call([self.a.builder,'--check-first','4'],5,input=raw0,artifact=root/'tape-build')
        tape=root/'tape.txt';put(tape,t)
        raw=self.call(['python3','-B',HERE/'study_pool_q19.py',ip,tape,'--outdir',root/'output',
                       '--keep-steps'],7,artifact=root/'plan-proc')
        p=json.loads(raw);jd(root/'plan.json',p)
        assert p['tape_sha256']==sha(t) and p['input_sha256']==row['input_sha256']
        assert (p['K'],p['T'],p['D'],p['q'])==(row['K'],row['T'],row['D'],19)
        prior={}
        replays={};vis=self.base/'official/tools/target/release/vis'
        for k in ('ded-min','pool-equal','pool-minT'):
            r=p['arms'][k]
            if r['reason']!='planned':
                replays[k]=dict(status=r['reason']);continue
            file=root/'output'/f'{k}.out';sig=sha(file.read_bytes())
            assert sig==r['output_sha256']
            if sig in prior:
                replays[k]=dict(replays[prior[sig]],verified_same_bytes_as=prior[sig]);continue
            jdir=root/k;jdir.mkdir()
            rawj=self.call([self.a.replay,ip,tape,file],8,artifact=jdir/'integer-proc')
            jr=json.loads(rawj)
            vo=self.call([vis,ip,file],9,cwd=jdir,artifact=jdir/'official-proc')
            md=re.fullmatch(rb'Score = ([0-9]+)\s*',vo)
            assert md,'vis error '+vo[:250].decode(errors='replace')
            val=int(md[1]);lo,hi=p['q19_abs_interval']
            assert 0<lo<=val<=hi and lo<=jr['score_math_estimate']<=hi,\
                   ('rounding disagreement',lo,val,hi,jr)
            assert (jr['V'],jr['H'],jr['O'],jr['ending_q_units'])==(
                       p['V'],p['H'],r['O'],p['rem_units'])
            assert val==jr['score_math_estimate'],('rounding boundary',val,jr)
            replays[k]=dict(status='official+integer',score=val,integer=jr,output_sha256=sig)
            prior[sig]=k
            # The scorer's stdout, stderr and hash are kept. SVG is not used.
            (jdir/'vis.html').unlink(missing_ok=True)
        values={d['score'] for d in replays.values() if d['status']=='official+integer'}
        assert len(values)<=1
        r=dict(case=row,predicted={a:v for a,v in p.items() if a!='steps'},replays=replays)
        jd(root/'verified.json',r);return r
    def invoke(self):
        try:
            selected=self.freeze()
            self.state['status']='running';self.status()
            for row in selected:
                self.state['current']=row['case'];self.status()
                self.done.append(self.one(row))
                self.status()
                print(f"verified {len(self.done)}/24 | {row['case']}",flush=True)
            self.state['status']='complete'
            self.state.pop('current',None)
        except Exception as e:
            self.state.update(status='inconclusive',error=repr(e))
            traceback.print_exc()
        self.status()
        jd(self.measured_summary_path(),summarize(self.done,self.state))
        return self.state['status']=='complete'
    def measured_summary_path(self):return self.m/'summary.json'

def summarize(rows,state):
    D=24
    by={}
    total=0;P=0;F=0;Fscreen=set()
    gateGeo=0;head=0;exact_wit=0
    for row in rows:
        r=row['predicted']; w=row['replays']; lay=row['case']['layer']
        p=by.setdefault(lay,dict(n=0,ded=0,pool=0,same_area=0,pool_only=0,ded_only=0,
                                both=0,neither=0,screen24=0,head24=0,witness38=0,sum_Dmin=0,sum_P=0))
        p['n']+=1
        d,e,f=(w[key]['status']=='official+integer' for key in ('ded-min','pool-equal','pool-minT'))
        F+=f
        for v,k in ((d,'ded'),(e,'same_area'),(f,'pool'),(f and not d,'pool_only'),
                    (d and not f,'ded_only'),(f and d,'both'),(not f and not d,'neither')):
            p[k]+=int(v)
        assert not(d and not f) and d==e
        if r['geom24_headroom_screen'] and f:
            gateGeo+=1;Fscreen.add(lay[0]);p['screen24']+=1
            if r['one_extra_gram_headroom_gate']:head+=1;p['head24']+=1
        if r['geom38_exact_scaled_tape_witness'] and f:exact_wit+=1;p['witness38']+=1
        p['sum_Dmin']+=r['Dmin'];p['sum_P']+=r['peak']
        total+=sum(x['status']=='official+integer' for x in w.values())
    assert len(rows)<=D
    return dict(status=state['status'],denominator=D,completed=len(rows),uninspected=D-len(rows),
                arms_official_and_integer=total,by_layer=by,pool_legal=F,screen24=gateGeo,
                screen24_K_bands=len(Fscreen),headroom24=head,witness38=exact_wit,
                next_stage_open=state['status']=='complete' and F>=16 and gateGeo>=6 and len(Fscreen)>=2 and head>=4)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for flag in ('base','k6','dest','builder','replay'):p.add_argument('--'+flag,type=Path,required=True)
    p.add_argument('--seconds',type=float,default=172)
    a=p.parse_args()
    a.builder=a.builder.resolve();a.replay=a.replay.resolve()
    raise SystemExit(0 if Runner(a).invoke() else 1)

if __name__=='__main__':main()
