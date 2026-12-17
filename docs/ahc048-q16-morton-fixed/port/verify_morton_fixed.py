#!/usr/bin/env python3
"""Morton fixed-only proof. No natural gen, rated run, or clock-performance measurement."""
import argparse,hashlib,json,re,subprocess
from pathlib import Path

OLD_KNOWN_SHA='2df0c2820e373774084e20d5f6e0575d7fe65a784ad64453de6732c75f5ff76d'
VIS_SHA='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
EXACT_SHA='1becea312a690becbb4e993483b61ff1c1f270c8886da5cbf60034691001e982'
def hs(raw):return hashlib.sha256(raw).hexdigest()
def sha(p):return hs(p.read_bytes())
def dump(p,x):p.write_text(json.dumps(x,indent=2,ensure_ascii=False)+'\n')
def call(a,d,name,raw=None):
    r=subprocess.run([str(e) for e in a],cwd=d,input=raw,capture_output=True,check=False,timeout=15)
    (d/(name+'.out')).write_bytes(r.stdout);(d/(name+'.err')).write_bytes(r.stderr)
    assert r.returncode==0,(name,r.returncode)
    return r.stdout,r.stderr

def proof(a):
    d=a.out;d.mkdir(exist_ok=False)
    c,_=call((a.probe,'--morton-unit'),d,'unit')
    units=json.loads(c)
    assert units['synthetic_exact']==96 and units['tile_pruned']>0 and units['equal_pruned']>0
    i=a.fixtures/'capacity23-direct-all20.in';t=a.fixtures/'capacity23-direct-all20.tape'
    e=a.fixtures/'capacity23-direct-all20.out'
    assert sha(a.vis)==VIS_SHA and sha(a.exact)==EXACT_SHA
    fixed=[]
    for zz in ('build','query','draw'):
        sub=d/zz;sub.mkdir()
        o,eb=call((a.probe,'--abort-demo',zz,t),sub,'candidate',i.read_bytes())
        m=re.fullmatch(rb'Q16MEDIUM ([^\r\n]+)\s*',eb)
        assert m
        tok=m[1].decode().split();s=dict(zip(tok[::2],tok[1::2],strict=True))
        assert s['stop']=={'build':'deadline-grid-count','query':'qa-grid-descend','draw':'deadline-render'}[zz]
        assert s['ready']==s['chosen']=='0' and s['actual']==s['old']=='445'
        assert o==e.read_bytes()
        p=sub/'candidate.out'
        off,_=call((a.vis,i,p),sub,'official')
        ex,_=call((a.exact,i,t,p),sub,'integer')
        assert re.fullmatch(rb'Score = 445\s*',off)
        (sub/'vis.html').unlink(missing_ok=True)
        y=json.loads(ex)
        assert (y['score_math_estimate'],y['H'],y['V'],y['O'])==(445,31,43,123)
        fixed.append(dict(stage=zz,actual=445,ready=False,chosen=False,output_sha=hs(o),trace=s))
    dump(d/'summary.json',dict(synthetic=units,forced_cut=fixed,source='synthetic only'))

def verify_known(a):
    new=a.port_known/'summary.json';old=a.kd_known/'summary.json'
    assert sha(old)==OLD_KNOWN_SHA and new.read_bytes()==old.read_bytes()
    records=json.loads(new.read_bytes())
    assert len(records)==18
    aggregate=[]
    for x in records:
        k=x['id']
        f=a.port_known/k;g=a.kd_known/k
        assert x['tape_sha']==sha(f/'made.tape')==sha(g/'made.tape')
        assert x['out_sha']==sha(f/'port.stdout')==sha(g/'port.stdout')
        assert int((f/'port-vis.stdout').read_text().split()[-1])==x['score']
        assert json.loads((f/'port-exact.stdout').read_bytes())['score_math_estimate']==x['score']
        w=json.loads((f/'port.stderr').read_bytes())
        assert w['grid_count']==w['grid_scatter']==w['mesh'] and w['grid_prefix']==32768
        assert w['grid_box']>=1000 and w['grid_point']>=15000
        q={k:v for k,v in w.items() if k.startswith('grid_')}
        aggregate.append(dict(id=x['id'],mesh=w['mesh'],**q))
    return dict(cases=18,old_kd_exact_match=True,kd_summary_sha=sha(old),morton_summary_sha=sha(new),
                counters=aggregate,time_measured=False)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('phase',choices=('toy-cuts','compare-known'))
    for k in ('out','probe','fixtures','vis','exact','kd-known','port-known'):
        p.add_argument('--'+k,type=Path)
    a=p.parse_args()
    for k,v in vars(a).items():
        if isinstance(v,Path):setattr(a,k,v.resolve())
    if a.phase=='toy-cuts':
        assert all(getattr(a,key) for key in ('out','probe','fixtures','vis','exact'))
        proof(a)
    else:
        assert a.kd_known and a.port_known
        x=verify_known(a)
        if a.out:
            a.out.mkdir(exist_ok=False);dump(a.out/'summary.json',x)
        print(json.dumps(x,indent=2))
if __name__=='__main__':main()
