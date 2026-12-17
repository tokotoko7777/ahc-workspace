#!/usr/bin/env python3
"""Pinned AHC048 assets, preflight and ranking. No solver is executed in this module."""
import argparse,csv,hashlib,json,os,re
from collections import Counter
from pathlib import Path

N=2000
PEOPLE=1205
UNIT=10**9
WINNER='montplusa'
WIN=1129730769846
AREL=242684049785
AABS=303227882
OLD_RANK=106
PINS={
    'A_ledger':'2b0854d99d3e261a255012e8420bb20403ada713b5438c9b4f7fc9a89423df36',
    'A_summary':'ea54f380f501e66e2b44a182f8afac845284bee4e8cbb438f7d644429dbf9426',
    'A_run':'60ae2bec6c12e2acb63e8b323460d47aa3efafc2e5a3e4ffdabb6ed32f4e7f08',
    'A_binding':'09aedc54d4b3d1af8aa496a1bb3ffaa95c17f021bc9dcfe79cb57d7051069a81',
    'A_source':'c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919',
    'A_binary':'61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490',
    'K45_solo_meta':'2ad1143c4a11b2e2a34a9450fbcd65d1265354bf32c530bbd14a9439022e1439',
    'K45_solo_old':'34c0a1b4c98eaa75d1722d2feeececab16db6042109338533990bc89a1b0b750',
    'D_source':'5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4',
    'D_binary':'3d941c9128619216cc116c78a22994f48da146bd7a21c860f8d9314ea8ab0cbb',
    'judge':'8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102',
    'bfs':'da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906',
    'bits':'b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e',
    'gate_manifest':'44ebf3642596bfea563d77db9032dfb82a4873322c76a78f1d4d27b9f50203e0',
    'gate_summary':'7e5f885a331e4a5c60d51efa20e48ea3cf740326546457911655cb4baf990b57',
    'gate_independent':'bf82e8dd78c130b9ff3f8a4b254c53ad58c9a6c9f93e6918c8ebcfac20a4eb67',
    'archive_inputs':'c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d',
    'archive_seeds':'e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04',
    'archive_scores':'94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715',
    'archive_ranks':'f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac',
}
ORDERED='3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408'
SOLO_GATE=('K0-T0-D0','K1-T1-D1','K2-T2-D0','K2-T2-D2','off-short','off-long','off-K6')
SOLO_K45=('K4-old-on','K5-old-on')
DEFAULT_LABEL='K0-T0-D0'
D_FLAGS=('q16-portfolio','0')
COMMON=('file','seed','input_sha','K','T','D')
MODELS=('AHC048_MORTON_APPROVAL','AHC048_MORTON_LOCK')
def auth():
    assert tuple(os.environ.get(k) for k in MODELS)==('approved','held')
def h(data):return hashlib.sha256(data).hexdigest()
def sha(p):
    d=hashlib.sha256()
    with p.open('rb') as f:
        while (b:=f.read(1<<20)):d.update(b)
    return d.hexdigest()
def j(p):return json.loads(p.read_bytes())
def csvr(p):return list(csv.DictReader(p.read_text().splitlines()))
def mj(p,d):
    with p.open('x') as f:json.dump(d,f,indent=2,ensure_ascii=False);f.write('\n')
def mc(p,ls):
    with p.open('x',newline='') as f:
        w=csv.DictWriter(f,list(ls[0]),lineterminator='\n');w.writeheader();w.writerows(ls)
def k4(r):return int(r['K'])==4 and int(r['T'])>=12004
def k5(r):return int(r['K'])==5 and int(r['T'])>=14005
def k6(r):return int(r['K'])==6 and int(r['T'])>=16006
def active(r):return 15<=int(r['K'])<=20 and 14000<=int(r['T'])<24000

def location(a):
    A,M,G,H=a.formal,a.morton,a.gate,a.history
    f=A/'run/formal-2000';g=G/'run'
    r=dict(A_ledger=f/'audit-cases.csv',A_summary=f/'audit.json',A_run=f/'run.json',
      A_binding=A/'run/verified/formal.csv',A_source=A/'src/k6_optin_single.cpp',A_binary=A/'bin/BD-optin',
      K45_solo_meta=A/'run/solo-gen/solo.csv',K45_solo_old=A/'run/solo-run/solo.json',
      D_source=M/'q16_morton_single.cpp',D_binary=M/'q16_morton_portfolio',judge=A/'bin/official-vis',
      bfs=A/'src/replay.py',bits=A/'src/replay_bits.py',gate_manifest=g/'frozen/manifest.json',
      gate_summary=g/'scored/summary.json',gate_independent=G/'after-audit.json')
    r.update({f'archive_{k}':H/'archive'/k for k in ('inputs','seeds','scores','ranks')})
    assert set(PINS)==set(r)
    return r

def seal(a,history=False):
    p=location(a)
    # Preparation does not even open the archival arrays or official input files.
    selected={k:sha(v) for k,v in p.items() if history or not k.startswith('archive_')}
    assert all(x==PINS[k] for k,x in selected.items())
    original=j(p['A_summary']);previous=j(p['A_run'])
    assert (original['formal_valid'],original['new_relative_on_common_min'],original['new_rank_equivalent'],
            original['slices']['all']['abs_sum_new_valid'],original['minima_changed'])==(N,AREL,OLD_RANK,AABS,0)
    assert original['common_leader']==[WINNER,WIN]
    assert previous['cores']==list(range(7)) and previous['worker_exit']==[0]*7 and previous['n']==N
    g=j(p['gate_summary']);aux=j(p['gate_independent'])
    assert g['pass_gate'] and not g['formal_opened'] and g['processed']==33
    assert aux['pass_gate'] and aux['summary_sha']==PINS['gate_summary']
    assert g['manifest_sha']==aux['manifest_sha']==PINS['gate_manifest']
    assert all(g['all_status'][k]=={'ok':33} for k in 'ABD')
    assert g['complete_candidate']=={'B':27,'D':27}
    assert all(g['pair_main'][k]['wins']==26 and g['pair_main'][k]['ties']==1 for k in 'AB')
    src=p['D_source'].read_text()
    assert src.startswith('#pragma GCC optimize("O3")') and src.count('requested=argc==1?"q16-portfolio":argv[1]')==1
    assert src.count('CountedGrid kd(tube,watch,z.grid)')==1 and '#define AHC048_Q16_MORTON_QA' not in src
    assert 'std::chrono::milliseconds(2400)' in src
    return p,dict(pinned_sha=PINS,verified_sha=selected,archive_contents_not_read=not history,
        original_baseline_absolute=AABS,original_baseline_relative=AREL,original_baseline_rank=OLD_RANK,
        historical_original_champion=WINNER,historical_original_champion_score=WIN,
        prior_morton_initial_gate_max_wall_ns=g['max_wall_ns']['D'],no_argument_default='q16-portfolio 0',
        no_formal_inputs_opened=True,no_solver_runs=True)

def solo_plan(a,p):
    # Pull only the identifiers/SHAs from already-frozen non-authentic metadata, not scores.
    g={r['id']:r for r in j(p['gate_manifest'])['rows']}
    old={r['label']:r for r in csvr(p['K45_solo_meta'])}
    assert set(SOLO_GATE)<=set(g) and set(SOLO_K45)<=set(old)
    results=[]
    def make(label,x,fn,group):
        d={k:str(x[k]) for k in ('seed','input_sha','K','T','D')}
        assert re.fullmatch('[0-9a-f]{64}',d['input_sha'])
        return dict(d,label=label,scope=group,input_path=str(fn),source='independent-morton' if label in g else 'old-solo')
    d=a.gate/'run/frozen'
    for label in SOLO_GATE:
        x=g[label];scope='q16' if label.startswith('K') else 'old-k6' if label=='off-K6' else 'off'
        assert x['file']==f'cases/{label}.txt'
        results.append(make(label,x,d/x['file'],scope))
    for lab in SOLO_K45:
        x=old[lab]
        fn=a.formal/'run/solo-gen'/x['file']/'in/0000.txt'
        assert Path(x['input_path']).resolve()==fn.resolve()
        results.append(make(lab,x,fn,'old-k4' if lab=='K4-old-on' else 'old-k5'))
    assert len(results)==len({r['seed'] for r in results})==len({r['input_sha'] for r in results})==9
    assert sum(active(r) for r in results)==4 and sum(k4(r) for r in results)==sum(k5(r) for r in results)==sum(k6(r) for r in results)==1
    return [dict(x,file=f'solo{i:02}',worker=6,mode='explicit') for i,x in enumerate(results)]+[
        dict(next(x for x in results if x['label']==DEFAULT_LABEL),file='solo-default',worker=6,mode='default')]

def relative(c,m):
    if c<=0:return 0
    # Both independently written half-up expressions must agree at ties.
    y=(2*UNIT*m+c)//(2*c)
    q,r=divmod(UNIT*m,c)
    assert 0<=y<=UNIT and y==q+(2*r>=c)
    return y
def total(c,m):return sum(relative(x,y) for x,y in zip(c,m,strict=True))
def verify_solo(path,expected_sha):
    assert sha(path)==expected_sha
    z=j(path)
    assert z['pass_solo'] and z['n']==z['valid']==10
    assert z['complete_active_explicit']==4 and z['default_hash_agrees'] and z['old_on_complete']
    assert z['max_wall_ns']<=2600000000 and z['genuine_opened']==False
    assert z['D_binary']==PINS['D_binary']
    return z

def authentic_files(a,p):
    # This is only reached with the separate formal token and a valid solo proof.
    bind=csvr(p['A_binding']);old=csvr(p['A_ledger']);meta=csvr(p['archive_inputs'])
    seeds=p['archive_seeds'].read_text().splitlines()
    assert len(bind)==len(old)==len(meta)==len(seeds)==len(set(seeds))==N
    hasher=hashlib.sha256();rows=[]
    for i,(z,o,g,e) in enumerate(zip(bind,old,meta,seeds,strict=True)):
        f=f'{i:04d}'
        assert z['file']==o['file']==g['file']==f and z['seed']==o['seed']==g['seed']==e
        assert tuple(o[k] for k in COMMON)==tuple(z[k] for k in COMMON)
        assert tuple(o[k] for k in ('K','T','D'))==tuple(g[k] for k in ('K','T','D'))
        assert o['status']=='ok' and int(o['worker'])==i%7
        c=int(o['new_valid_cost'])
        assert c==int(o['cost'])==int(o['official'])==int(o['independent_bits'])==int(o['independent_bfs'])>0
        assert int(o['common_min'])==int(o['history_min']) and c>=int(o['history_min'])
        assert int(o['new_relative'])==relative(c,int(o['history_min']))
        inp=a.history/'cases'/(f+'.txt');raw=inp.read_bytes()
        k,t,d=map(int,(z['K'],z['T'],z['D']))
        assert tuple(map(int,raw.splitlines()[0].split()))==(20,k,1000,t,d)
        assert h(raw)==o['input_sha']
        assert inp.resolve()==Path(z['input_path']).resolve()  # exact previous official tree
        hasher.update(raw)
        rows.append(dict(**{k:o[k] for k in COMMON},input_path=str(inp),worker=i%7,mode='explicit',
           A_cost=c,A_joint_original=int(o['new_relative']),A_worker=int(o['worker']),A_wall=o['wall'],
           A_cpu=o['cpu'],A_out_sha=o['out_sha'],A_ops=int(o['ops']),A_pours=int(o['pours']),
           A_k4_choice=int(o['k4_choice']),A_k5_choice=int(o['k5_choice']),A_k6_choice=int(o['k6_choice']),
           A_k4_full=int(o['k4_done19'])==int(o['k4_done38'])==1000,
           A_k5_full=int(o['k5_done19'])==int(o['k5_done38'])==1000,
           A_k6_full=int(o['k6_ready'])==1 and int(o['k6_done'])==1000,
           history_min=int(o['history_min']),original_champion_cost=int(o['original_champion_cost'])))
    assert hasher.hexdigest()==ORDERED and len({r['input_sha'] for r in rows})==N
    assert sum(int(r['A_cost']) for r in rows)==AABS and sum(r['A_joint_original'] for r in rows)==AREL
    assert (sum(k4(r) for r in rows),sum(k5(r) for r in rows),sum(k6(r) for r in rows))==(76,56,74)
    return rows

def historic(p):
    with p['archive_scores'].open(newline='') as f:
        t=csv.reader(f);head=next(t)
        assert head[:2]==['min',str(UNIT)]
        data={}
        for name,*line in t:
            assert name not in data
            row=list(map(int,line));assert len(row)==N
            data[name]=row
    assert len(data)==PEOPLE
    mins=[min(x for x in z if x>0) for z in zip(*data.values(),strict=True)]
    if len(head)==N+2:
        assert list(map(int,head[2:]))==mins
    else:
        # The SHA-pinned official archive has a visualizer URL, not minima, after its two fields.
        assert head==['min',str(UNIT),'https://img.atcoder.jp/ahc048/lI5DXOAV.html']
    own={name:total(r,mins) for name,r in data.items()}
    assert own[WINNER]==WIN==max(own.values())
    assert [x for x in own if own[x]==WIN]==[WINNER]
    standing=j(p['archive_ranks'])
    assert [x['UserScreenName'] for x in standing if x['Place']==1]==[WINNER]
    assert 1+sum(x>AREL for x in own.values())==OLD_RANK
    return data,mins,own

def formal_metadata(a):
    auth()
    assert a.phase=='preflight' and a.formal_go
    ready=verify_solo(a.solo_proof,a.solo_sha)
    p,z=seal(a,history=True)
    rows=authentic_files(a,p)
    data,mins,own=historic(p)
    for i,r in enumerate(rows):
        assert r['history_min']==mins[i] and r['original_champion_cost']==data[WINNER][i]
    assert j(a.solo_proof)['default_label']==DEFAULT_LABEL
    solo=solo_plan(a,p)
    assert not set(r['input_sha'] for r in solo)&set(r['input_sha'] for r in rows)
    assert not set(r['seed'] for r in solo)&set(r['seed'] for r in rows)
    a.out.mkdir(exist_ok=False)
    f=a.out/'formal.csv';mc(f,rows)
    z.update(phase='formal-preflight',no_formal_inputs_opened=False,
             formal_csv_sha=sha(f),solo_sha=a.solo_sha,morton_scope=sum(active(r) for r in rows),
             input_digest_ordered=ORDERED,history_n=PEOPLE,official_n=N)
    mj(a.out/'formal-lock.json',z)
    print(json.dumps(dict(formal_csv_sha=sha(f),formal_lock_sha=sha(a.out/'formal-lock.json'),
                          cases=N,historical_rows=PEOPLE,baseline_rows=N,no_solver=True)),flush=True)

def unit():
    m=[5,7,11];a=[10,14,0];b=[9,10,13]
    c=[min(x for x in z if x>0) for z in zip(m,a,b)]
    assert c==m and relative(0,5)==0 and relative(2048,1)==488281
    assert relative(1024,1)==976563 and relative(19,19)==UNIT
    h0={'winner':[10,11,10],'other':[12,9,12]}
    n=[9,9,10];a0=[13,8,11];d=[9,10,0]
    h1=[min(x for x in z if x>0) for z in zip(n,a0,d)]
    assert h1==[9,8,10] and max(total(v,h1) for v in h0.values())>total(d,h1)
    print('unit: two exact rounding forms, half tie, invalid zero, common minima, strict leader')

def common_args(p):
    for n in ('formal','morton','gate','history','out'):
        p.add_argument('--'+n,type=Path)
def resolve(a):
    for k,v in vars(a).items():
        if isinstance(v,Path):setattr(a,k,v.resolve())
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('phase',choices=('unit','seal','preflight'))
    common_args(p)
    p.add_argument('--solo-proof',type=Path);p.add_argument('--solo-sha')
    p.add_argument('--formal-go',action='store_true')
    a=p.parse_args();resolve(a)
    if a.phase=='unit':unit();return
    assert a.formal and a.morton and a.gate and a.history
    if a.phase=='seal':
        p,z=seal(a);rows=solo_plan(a,p)
        if a.out:
            a.out.mkdir(exist_ok=False)
            mc(a.out/'solo10.csv',rows);z['solo_plan_sha']=sha(a.out/'solo10.csv')
            mj(a.out/'asset-seal.json',z)
        print(json.dumps(z,indent=2));return
    assert a.out and a.solo_proof and a.solo_sha
    formal_metadata(a)
if __name__=='__main__':main()
