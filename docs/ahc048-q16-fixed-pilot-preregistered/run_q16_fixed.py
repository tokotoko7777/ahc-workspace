#!/usr/bin/env python3
"""AHC048 q16-vs-106 fixed screening. No timing comparison or ranked run."""
import argparse
from collections import Counter
import csv
from fractions import Fraction
import hashlib
import json
import math
import os
from pathlib import Path
import re
import statistics
import subprocess
import sys
import traceback

ORIGIN = 0x6A484816C8903F27
GAMMA = 0x9E3779B97F4A7C15
MASK = (1 << 64) - 1
BLOCK = 512
N_MAIN = 18
GUARDS = ('off-short', 'off-above-guarantee', 'off-mid-K', 'off-K6-active')
MAIN = tuple(f'K{k}-T{t}-D{d}' for k in range(3) for t in range(2) for d in range(3))
ORDER = MAIN + GUARDS
OLD_MODE = ('k6-portfolio', '0')
W16_CASES = ('20-1', '20-2', '21-0', '21-1', '21-2')
Q19_MANIFEST = 'e07792d53caacd5861fd332d6d2df2af40b2f1d241933671b2ecc414d39e83f6'
Q24_MANIFEST = 'dabad6643b91a243607f4adc720ded5571c3fff1b74ab224c2797f8afcb78178'
W16_META = '46e251b080b0a9025325f5234e3d999a351ac157d965a65bd0cffdd8ca382477'
PINS = {
    'old': '61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490',
    'old_source': 'c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919',
    'gen': '03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72',
    'vis': '8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102',
    'old_bfs': 'da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906',
    'old_bits': 'b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e',
    'q16_source': '5bf337afd2fb8cfe90e78fa056e7cb9de61532f968e266f5ab243792db432f71',
    'q16_bin': 'bea6a677cfd6168573fe19533f1afbe08471e74acb7e87c47b8db73a121ef375',
    'q16_render': 'b2b6ad5bccbb083b442ff9d71bf6e07104f8d5fb107bc3bad5249df7e4a9aa85',
    'q16_oracle': '050c5a4214b2890f0f106818b894d8addaff5e18f19bc7e970253bc1e5ce15a9',
    'q16_plan': 'f2c4f0f8a393d7b0d9ad0a63bd7eed2e3585ced2235cd759f0c43231d19295dc',
    'q16_base': '54c1752c6553017e224b62034eb28731c127adcd00b3c592e46f73b471f0bcde',
    'q16_exact': '1becea312a690becbb4e993483b61ff1c1f270c8886da5cbf60034691001e982',
    'q16_exact_source': '7c3df23c8c01d590d73ed11ec3be2817fbde8d38f8cda05f8d5745c75967151b',
}

def h(x):
    return hashlib.sha256(x).hexdigest()

def hash_file(p):
    return h(p.read_bytes())

def dump(p,x):
    put(p,(json.dumps(x,indent=2,ensure_ascii=False)+'\n').encode())

def put(p,x):
    q=p.with_name('.'+p.name+'.tmp')
    q.write_bytes(x)
    q.replace(p)

def load(p):
    return json.loads(p.read_bytes())

def tab(p):
    return list(csv.DictReader(p.read_text().splitlines()))

def seed(i):
    z=(ORIGIN+GAMMA*(i+1))&MASK
    z=((z^(z>>30))*0xbf58476d1ce4e5b9)&MASK
    z=((z^(z>>27))*0x94d049bb133111eb)&MASK
    return z^(z>>31)

def cell(K,T,D):
    assert 4<=K<=20 and 4000<=T<=64000 and 10<=D<=10000
    if 15<=K and 14000<=T:
        return f'K{(K-15)//2}-T{int(T>=24000)}-D{0 if D<100 else 1 if D<1000 else 2}'
    if 15<=K and T<=6000:
        return GUARDS[0]
    if 15<=K and 10038<=T<14000:
        return GUARDS[1]
    if 7<=K<=14 and T>=14000:
        return GUARDS[2]
    if K==6 and T>=16006:
        return GUARDS[3]
    return None

def select(meta):
    cuts={}
    for x in meta:
        c=cell(x['K'],x['T'],x['D'])
        if c is not None:
            cuts.setdefault(c,x)
    return [dict(cuts[k],id=k,scope='main' if k in MAIN else 'off')
            for k in ORDER if k in cuts]

def runtime(root,short):
    old=root/'ahc048_k6_formal_prepared_20261217'
    q19=root/'q19-pool-root.YyDSrFGB'
    src=short/'ahc048-q16-short-rails'
    m=dict(old=old/'bin/BD-optin',old_source=old/'src/k6_optin_single.cpp',
        gen=old/'bin/official-gen',vis=old/'bin/official-vis',
        old_bfs=old/'src/replay.py',old_bits=old/'src/replay_bits.py',
        q16_source=src/'make_tape_q16.cpp',q16_bin=short/'make_tape_q16',
        q16_render=src/'short_rails_q16.py',q16_oracle=src/'reusable_wells48.py',
        q16_plan=src/'matched_pool48.py',q16_base=src/'study_pool_q19.py',
        q16_exact=q19/'replay_q19_exact',q16_exact_source=q19/'replay_q19_exact.cpp')
    assert set(m)==set(PINS)
    for key,p in m.items():
        assert hash_file(p)==PINS[key], f'frozen dependency {key} changed: {p}'
    return m

def known_inputs(root,extra_seeds,extra_hashes):
    prior=[];seeds=set();ih=set()
    q19=root/'q19-pool-root.YyDSrFGB/run-q19/frozen'
    q24=root/'q24-pool-root.67PNHNFB/run-q24/frozen'
    formal=root/'ahc048_k6_formal_prepared_20261217/run'
    dose=root/'ahc048_dose_residue_balance_20261217'
    wide=root/'ahc048_k6_wide_gate_20261217/run/frozen'
    pilot=root/'ahc048_k6_same_time_prereg_20261217/run/frozen'
    def label(p):
        if p.is_relative_to(root):return str(p.relative_to(root))
        return p.name
    def add(p,kind):
        raw=p.read_bytes();x=[]
        if kind=='seed-lines':
            x=list(map(int,raw.split()))
        elif kind.startswith('seed-csv'):
            rows=list(csv.DictReader(raw.decode().splitlines()))
            assert rows and 'seed' in rows[0]
            x=[int(a['seed']) for a in rows]
            if kind.endswith('+hash'):
                for r in rows:
                    s=r['input_sha']
                    assert re.fullmatch(r'[0-9a-f]{64}',s)
                    ih.add(s)
        elif kind=='hash-lines':
            for s in raw.decode().split():
                assert re.fullmatch(r'[0-9a-f]{64}',s)
                ih.add(s)
        else:
            raise AssertionError(kind)
        assert all(0<=s<=MASK for s in x)
        seeds.update(x)
        prior.append(dict(path=label(p),kind=kind,sha256=h(raw),n_seed=len(x)))
    assert hash_file(q19/'manifest.json')==Q19_MANIFEST
    assert hash_file(q24/'manifest.json')==Q24_MANIFEST
    m19=load(q19/'manifest.json');m24=load(q24/'manifest.json')
    for z,streams in ((q19,m19['streams']),(q24,m24['meta_batches'])):
        add(z/'excluded.txt','seed-lines')
        for item in streams:
            b=item['batch']
            p=z/f'meta{b}.csv'
            assert hash_file(p)==item.get('metadata_sha256',item.get('meta_sha'))
            add(z/f'seeds{b}.txt','seed-lines')
            add(p,'seed-csv')
    for r in m19['selected_entries']:
        assert int(r['seed']) in seeds
        ih.add(r['input_sha256'])
    for r in m24['selection']:
        assert int(r['seed']) in seeds
        ih.add(r['input_sha'])
    w=dose/'run/q19-w16-known-five-20261217.lb4OjYZk/actual/metadata.json'
    assert hash_file(w)==W16_META
    e=load(w)
    assert tuple(e['cases'])==W16_CASES
    lookup={r['case']:r for r in m19['selected_entries']}
    w_rows=[]
    for case in W16_CASES:
        x=e['known_input_tape_sha256'][f'measured/{case}/input.txt']
        r=lookup[case]
        assert r['input_sha256']==x and int(r['seed']) in seeds and x in ih
        w_rows.append(dict(case=case,seed=r['seed'],input_sha=x))
    for base in (formal/'preregistered',wide,pilot):
        add(base/'excluded-seeds.txt','seed-lines')
        add(base/'excluded-input-hashes.txt','hash-lines')
    add(wide/'all-seeds-predeclared.csv','seed-csv')
    for f in sorted((pilot/'generated').glob('*/seeds.txt')):
        add(f,'seed-lines')
    assert len(tab(formal/'verified/formal.csv'))==2000 and len(tab(formal/'preregistered/solo9-planned.csv'))==9
    add(formal/'preregistered/solo9-planned.csv','seed-csv')
    add(formal/'solo-gen/solo.csv','seed-csv+hash')
    add(formal/'verified/formal.csv','seed-csv+hash')  # only seed and input hash, never costs/coordinates
    add(dose/'official/formal-seeds.txt','seed-lines')
    add(dose/'official/tools/seeds.txt','seed-lines')
    add(root/'ahc048_k6_q30_20261217/run/fresh/seeds.txt','seed-lines')
    distributed=sorted((dose/'official/tools/in').glob('*.txt'))
    assert len(distributed)==100
    for p in distributed:ih.add(hash_file(p))
    for p in extra_seeds:add(p,'seed-lines')
    for p in extra_hashes:add(p,'hash-lines')
    return seeds,ih,dict(sources=prior,w16_manifest_sha=W16_META,w16_cases=w_rows,
                         q19_manifest_sha=Q19_MANIFEST,q24_manifest_sha=Q24_MANIFEST)

def call(args,limit,log,inp=None,cwd=None):
    args=list(map(str,args))
    try:
        r=subprocess.run(args,input=inp,cwd=cwd,capture_output=True,timeout=limit,check=False)
    except subprocess.TimeoutExpired as x:
        put(log.with_suffix('.stdout'),x.stdout or b'')
        put(log.with_suffix('.stderr'),x.stderr or b'')
        raise RuntimeError('operational watchdog: '+Path(args[0]).name) from x
    put(log.with_suffix('.stdout'),r.stdout)
    put(log.with_suffix('.stderr'),r.stderr)
    if r.returncode!=0:
        raise RuntimeError(f'{Path(args[0]).name}: exit {r.returncode}; see captured stderr')
    return r.stdout,r.stderr

def header(raw):
    a=list(map(int,raw.splitlines()[0].split()))
    assert len(a)==5 and a[0]==20 and a[2]==1000
    return dict(zip(('N','K','H','T','D'),a,strict=True))

def save_guarded_manifest(f,x):
    dump(f/'manifest.json',x)
    sha=hash_file(f/'manifest.json')
    put(f/'manifest.sha256',f'{sha}  manifest.json\n'.encode())
    print(f'INPUT FREEZE {len(x["rows"])}/{len(ORDER)} sha={sha}',flush=True)

def freeze(a,m):
    dst=a.dest;dst.mkdir(exist_ok=False)
    f=dst/'frozen';f.mkdir()
    (f/'cases').mkdir()
    banned,hashes,evidence=known_inputs(a.root,a.extra_seeds,a.extra_hashes)
    put(f/'excluded-seeds.txt',''.join(f'{s}\n' for s in sorted(banned)).encode())
    put(f/'excluded-input-hashes.txt',''.join(f'{s}\n' for s in sorted(hashes)).encode())
    dump(f/'exclusion-proof.json',evidence)
    meta=[];issued=[];choices=[]
    for b in range(2):
        asks=[(j,seed(j)) for j in range(b*BLOCK,(b+1)*BLOCK) if seed(j) not in banned]
        s=f/f'seeds{b}.txt'
        put(s,''.join(f'{y}\n' for _,y in asks).encode())
        sub=f/f'gen{b}'
        raw,_=call((m['gen'],'-v',s,'-d',sub),15,f/f'gen-meta{b}')
        put(f/f'meta{b}.csv',raw)
        block=tab(f/f'meta{b}.csv')
        assert len(block)==len(asks)
        for i,(z,(pos,s0)) in enumerate(zip(block,asks,strict=True)):
            assert z['file']==f'{i:04d}' and int(z['seed'])==s0
            md={k:int(z[k]) for k in ('K','T','D')}
            meta.append(dict(md,seed=s0,stream_index=pos,origin_file=f'gen{b}/{z["file"]}.txt'))
        issued.append(dict(block=b,generated=len(asks),seeds_sha=hash_file(s),metadata_sha=h(raw)))
        choices=select(meta)
        if len(choices)==len(ORDER):break
    assert len(meta)==len({x['seed'] for x in meta})
    chosen=[];collision=[]
    for x in choices:
        raw=(f/x['origin_file']).read_bytes();p=header(raw);b=h(raw)
        assert all(x[k]==p[k] for k in ('K','T','D'))
        if b in hashes or b in {r['input_sha'] for r in chosen}:
            collision.append(x['id'])
        rel='cases/'+x['id']+'.txt'
        put(f/rel,raw)
        chosen.append(dict(x,input_sha=b,input_file=rel))
    e=dict(version=1,status=('frozen' if len(chosen)==len(ORDER) and not collision else 'failed'),
        seed_origin=f'{ORIGIN:#x}',block=BLOCK,issued=issued,rows=chosen,
        missing=[k for k in ORDER if not any(x['id']==k for x in chosen)],collisions=collision,
        excluded_seeds_sha=hash_file(f/'excluded-seeds.txt'),
        excluded_hashes_sha=hash_file(f/'excluded-input-hashes.txt'),
        exclusion_proof_sha=hash_file(f/'exclusion-proof.json'),
        runner_sha=hash_file(Path(__file__)),runtime_pins=PINS,
        old_mode=list(OLD_MODE),main_n=N_MAIN,off_n=len(GUARDS))
    save_guarded_manifest(f,e)
    if e['status']!='frozen':raise SystemExit('selection shortfall or hash collision: retain, no replacement')

def reload(a):
    f=a.dest/'frozen'
    x=h((f/'manifest.json').read_bytes());assert x==a.manifest_sha
    assert (f/'manifest.sha256').read_text()==f'{x}  manifest.json\n'
    e=load(f/'manifest.json')
    assert e['status']=='frozen' and e['runner_sha']==hash_file(Path(__file__))
    assert e['runtime_pins']==PINS and e['old_mode']==list(OLD_MODE)
    assert [r['id'] for r in e['rows']]==list(ORDER)
    assert len({r['input_sha'] for r in e['rows']})==len(ORDER)
    assert len({r['seed'] for r in e['rows']})==len(ORDER)
    for r in e['rows']:
        raw=(f/r['input_file']).read_bytes();p=header(raw)
        assert h(raw)==r['input_sha'] and all(r[k]==p[k] for k in ('K','T','D'))
        assert r['id']==cell(p['K'],p['T'],p['D'])
    return f,e

def official(m,i,o,d):
    raw,_=call((m['vis'],i,o),10,d/'judge',cwd=d)
    match=re.fullmatch(rb'Score = ([0-9]+)\s*',raw)
    assert match and int(match[1])>0,'official vis did not yield a positive absolute score'
    (d/'vis.html').unlink(missing_ok=True)
    return int(match[1])

def trace(s,tag,optional=False):
    rr=[r.split()[1:] for r in s.decode().splitlines() if r.startswith(tag+' ')]
    if optional and not rr:return None
    assert len(rr)==1,(tag,len(rr))
    return dict(zip(rr[0][::2],rr[0][1::2],strict=True))

def old_trace(s,z,score):
    t=trace(s,'TRACE048');k=trace(s,'K4DUAL');r=trace(s,'RUN048')
    k5=trace(s,'K5PILOT',True);k6=trace(s,'K6PILOT',True)
    elig=(z['id']=='off-K6-active')
    assert t['fixed']=='0' and k['arm']=='3' and k['applicable']=='0'
    assert k['chosen']=='0' and k['q19_done']==k['q38_done']=='0'
    assert k5 is None and bool(k6)==elig and k['old']==r['actual']
    if k6 is not None:
        assert k6['arm']=='2' and k6['old']==r['actual']
        assert k6['chosen'] in ('0','30')
    assert score==int((k6 if k6 is not None else r)['actual'])
    return dict(base_completed=int(t['completed']),base_called=int(t['called']),
                base_render_stop=t['stop'],k6_trace=bool(k6),k6_ready=int(k6['ready']) if k6 else None,
                k6_chosen=int(k6['chosen']) if k6 else None)

def score_terms(cost,pours,ops,r):
    mat=r['D']*(pours-1000)
    assert pours>=1000 and 1000+pours<=ops<=r['T'] and cost>=1+mat
    return dict(cost=cost,pours=pours,ops=ops,material=mat,error=cost-1-mat,
                extra_pours=pours-1000,spare_ops=r['T']-ops)

def capture_one(m,p,r,d,bfs,bits):
    data=p.read_bytes()
    o=d/'output.txt'
    ob,eb=call((m['old'],*OLD_MODE),6,d/'solver',inp=data)
    put(o,ob)
    cost=official(m,p,o,d)
    v=bfs(data,ob);u=bits(data,ob)
    assert v[:3]==u[:3] and v[0]==cost
    out=score_terms(cost,v[1],v[2],r)
    return dict(out,status='official+bfs+bits',out_sha=h(ob),stderr_sha=h(eb),
                raw_E=v[-1],trace=old_trace(eb,r,cost))

def capture(a,m,f,e):
    d=a.dest/'incumbent';d.mkdir()
    sys.path.insert(0,str(m['old_bfs'].parent))
    from replay import replay
    from replay_bits import replay_bits
    for r in e['rows']:
        z=d/r['id'];z.mkdir()
        p=f/r['input_file']
        try:
            row=capture_one(m,p,r,z,replay,replay_bits)
        except Exception as exc:
            row=dict(status='process-error',detail=repr(exc))
            traceback.print_exc()
        dump(z/'result.json',row)
        print('CAPTURE',r['id'],row['status'],flush=True)
    snap=dict(manifest_sha=a.manifest_sha,results=[
        dict(id=k,row_sha=hash_file(d/k/'result.json')) for k in ORDER])
    dump(d/'frozen-capture.json',snap)
    sha=hash_file(d/'frozen-capture.json')
    put(d/'frozen-capture.sha256',f'{sha}  frozen-capture.json\n'.encode())
    print(f'INCUMBENT FREEZE sha={sha}; q16 not run',flush=True)

def candidate_one(m,inp,r,d):
    raw=inp.read_bytes();f=d/'tape.txt'
    t,se=call((m['q16_bin'],'--check-first','4'),10,d/'builder',inp=raw)
    qb=re.fullmatch(rb'mesh=(\d+) unique=(\d+) brute_checks=4\s*',se)
    K=r['K'];expected=K+15*math.comb(K,2)+105*math.comb(K,3)
    assert qb and int(qb[1])==expected and 1<=int(qb[2])<=expected
    put(f,t)
    o=d/'output.txt'
    jb,_=call((sys.executable,'-B',m['q16_render'],'--input',inp,'--tape',f,'--out',o),
              12,d/'layout')
    g=json.loads(jb)
    assert g['input_sha256']==r['input_sha'] and g['tape_sha256']==h(t) and g['P']<=K+3
    if g['status'] in ('T-base','T-with-body'):
        assert not o.exists()
        return dict(status='base-T-unavailable' if g['status']=='T-base' else 'body-capacity-unavailable',
                    renderer=g)  # keep in denominator; unexpected under this proven scope
    assert g['status']=='planned' and o.is_file()
    x,_=call((m['q16_exact'],inp,f,o),10,d/'exact')
    v=json.loads(x)
    cost=official(m,inp,o,d)
    assert cost==v['score_math_estimate'] and v['H']==1000
    assert g['mathematical_cost_interval']==[cost,cost]
    assert (v['O'],v['V'],v['ending_q_units'])==(g['O'],g['V'],g['ending_q_units'])
    assert g['P']<=g['B_need']<=23 and v['O']<=10038
    out=score_terms(cost,v['V'],v['O'],r)
    assert out['material']==g['material_cost'] and g['error_term_interval']==[out['error']]*2
    assert out['ops']==1000+out['pours']+g['opens']+g['cuts']+g['reuse_detaches']
    assert g['out_sha256']==hash_file(o)
    return dict(out,status='official+exact',out_sha=g['out_sha256'],tape_sha=h(t),raw_E=v['error_sum'],
                P=g['P'],B_need=g['B_need'],direct=g['direct'],opens=g['opens'],cuts=g['cuts'],
                reuse_detaches=g['reuse_detaches'],ending_q_units=v['ending_q_units'],mesh=expected)

def unchanged(b,x):
    return dict(status='pass-through',out_sha=h(x)) if b.get('out_sha')==h(x) else dict(status='invalid-guard')

def compare(a,m,f,e):
    prev=a.dest/'incumbent'
    s=prev/'frozen-capture.json'
    assert hash_file(s)==a.capture_sha
    snap=load(s)
    assert snap['manifest_sha']==a.manifest_sha
    assert [x['id'] for x in snap['results']]==list(ORDER)
    for r in snap['results']:
        assert hash_file(prev/r['id']/'result.json')==r['row_sha']
    dst=a.dest/'paired';dst.mkdir()
    rows=[]
    for r in e['rows']:
        z=dst/r['id'];z.mkdir()
        q=prev/r['id'];b=load(q/'result.json')
        if b['status']=='official+bfs+bits':
            old_bytes=(q/'output.txt').read_bytes()
            assert h(old_bytes)==b['out_sha']
        else:
            old_bytes=None
        if r['scope']=='off':
            # Physical offline dispatcher verification. No second run and no q16 call.
            if old_bytes is not None:
                o=z/'output.txt'
                put(o,old_bytes)
                c=unchanged(b,o.read_bytes())
            else:c=dict(status='invalid-guard')
        else:
            try:
                c=candidate_one(m,f/r['input_file'],r,z)
            except Exception as exc:
                c=dict(status='process-error',detail=repr(exc));traceback.print_exc()
        row=dict(r,incumbent=b,q16=c)
        dump(z/'result.json',row)
        rows.append(row)
        print('PAIR',r['id'],b['status'],c['status'],flush=True)
    write_report(a,rows,dst)

def metrics(rows,expected):
    counters=Counter();failures=Counter();d=[];u=[];best0=[];parts=Counter()
    for r in rows:
        a,b=r['incumbent'],r['q16']
        p,q=a['status']=='official+bfs+bits',b['status']=='official+exact'
        counters['both' if p and q else 'old_only' if p else 'q16_only' if q else 'neither']+=1
        if not(p and q):
            failures[f'{a["status"]}|{b["status"]}']+=1
            continue
        v=a['cost']-b['cost']
        assert v==a['material']-b['material']+a['error']-b['error']
        u.append(v);d.append(Fraction(v,a['cost']))
        best0.append((v,r['id']))
        for k in ('cost','material','error','pours','ops'):
            parts['old_'+k]+=a[k];parts['q16_'+k]+=b[k]
        counters['P>20_physical_only']+=int(b['P']>20)
    worst=min(d) if d else None
    med=statistics.median(d) if d else None
    wins=sum(x>0 for x in u)
    sb=sum(u)-max(u) if u else None
    sbf=sum(d)-max(d) if d else None
    gate=(len(rows)==expected==len(u) and 2*wins>expected and med>=Fraction(3,100)
          and worst>=-Fraction(5,100) and sb>0 and sbf>0)
    return dict(denominator=expected,processed=len(rows),n_both=len(u),feasibility=dict(counters),
                nonpaired_statuses=dict(failures),wins=wins,ties=sum(x==0 for x in u),losses=sum(x<0 for x in u),
                delta_absolute=sum(u) if u else None,parts=dict(parts),
                median_relative=float(med) if med is not None else None,
                median_relative_exact=str(med) if med is not None else None,
                worst_relative=float(worst) if worst is not None else None,
                maximum_deterioration=float(max(0,-worst)) if worst is not None else None,
                maximum_deterioration_exact=str(max(0,-worst)) if worst is not None else None,
                worst_case_ids=[r['id'] for r in rows if worst is not None and
                    r['incumbent']['status']=='official+bfs+bits' and r['q16']['status']=='official+exact' and
                    Fraction(r['incumbent']['cost']-r['q16']['cost'],r['incumbent']['cost'])==worst],
                drop_largest_absolute_delta=sb,drop_largest_fraction_sum=float(sbf) if sbf is not None else None,
                drop_largest_fraction_sum_exact=str(sbf) if sbf is not None else None,
                largest_gain_case=max(best0)[1] if best0 else None,gate=bool(gate))

def summary(rows):
    m=[r for r in rows if r['scope']=='main']
    off=[r for r in rows if r['scope']=='off']
    g=sum(r['incumbent'].get('out_sha')==r['q16'].get('out_sha') and
          r['q16']['status']=='pass-through' for r in off)
    by={}
    for n,c in (('K',3),('T',2),('D',3)):
        for i in range(c):
            label=f'{n}{i}';slice_=[r for r in m if label in r['id'].split('-')]
            t=metrics(slice_,N_MAIN//c);t.pop('gate');by[label]=t
    res=metrics(m,N_MAIN)
    return dict(main=res,by_axis=by,off=dict(denominator=len(GUARDS),processed=len(off),preserved=g),
                structural_gate_open=(res['gate'] and g==len(off)==len(GUARDS)),
                formal_time_used=False,same_time_comparison=False,rank_change=False)

def write_report(a,rows,d):
    dump(d/'summary.json',dict(summary(rows),manifest_sha=a.manifest_sha,capture_sha=a.capture_sha))
    fields=['id','scope','seed','input_sha','K','T','D','old_status','q16_status','old_out_sha','q16_out_sha']
    terms=('cost','pours','ops','material','error','raw_E')
    fields.extend(f'{k}_{j}' for k in ('old','q16') for j in terms)
    fields+=['P','B_need','direct','ending_q_units','opens','cuts','reuse_detaches','delta_cost_old_minus_q16']
    with (d/'cases.csv').open('x') as s:
        w=csv.DictWriter(s,fields,lineterminator='\n')
        w.writeheader()
        for r in rows:
            z={k:r[k] for k in ('id','scope','seed','input_sha','K','T','D')}
            for name,x in (('old',r['incumbent']),('q16',r['q16'])):
                z.update({f'{name}_{k}':x.get(k) for k in ('status','out_sha',*terms)})
            z.update({k:r['q16'].get(k) for k in ('P','B_need','direct','ending_q_units','opens','cuts','reuse_detaches')})
            if z['old_cost'] is not None and z['q16_cost'] is not None:
                z['delta_cost_old_minus_q16']=z['old_cost']-z['q16_cost']
            w.writerow(z)

def readback(a,f,e):
    d=a.dest/'paired'
    snap=a.dest/'incumbent/frozen-capture.json'
    assert hash_file(snap)==a.capture_sha
    rr=load(snap)
    assert rr['manifest_sha']==a.manifest_sha and [x['id'] for x in rr['results']]==list(ORDER)
    rows=[]
    for r,lock in zip(e['rows'],rr['results'],strict=True):
        k=r['id'];bo=a.dest/'incumbent'/k
        assert hash_file(bo/'result.json')==lock['row_sha']
        one=load(d/k/'result.json')
        assert all(one[f]==v for f,v in r.items()) and one['incumbent']==load(bo/'result.json')
        b,c=one['incumbent'],one['q16']
        if b['status']=='official+bfs+bits':
            assert hash_file(bo/'output.txt')==b['out_sha']
            assert hash_file(bo/'solver.stderr')==b['stderr_sha']
            assert (bo/'judge.stdout').read_text().split()==['Score','=',str(b['cost'])]
        if c['status'] in ('official+exact','pass-through'):
            assert hash_file(d/k/'output.txt')==c['out_sha']
        if c['status']=='official+exact':
            assert hash_file(d/k/'tape.txt')==c['tape_sha']
            assert (d/k/'judge.stdout').read_text().split()==['Score','=',str(c['cost'])]
        if c['status']=='pass-through':
            assert r['scope']=='off' and c['out_sha']==b['out_sha'] and not (d/k/'builder.stdout').exists()
        rows.append(one)
    assert load(d/'summary.json')==dict(summary(rows),manifest_sha=a.manifest_sha,capture_sha=a.capture_sha)
    table=tab(d/'cases.csv')
    assert len(table)==len(rows)
    for row,t in zip(rows,table,strict=True):
        for k in ('id','scope','seed','input_sha','K','T','D'):
            assert t[k]==str(row[k])
        for name,key in (('old','incumbent'),('q16','q16')):
            for field in ('status','out_sha','cost','pours','ops','material','error','raw_E'):
                y=row[key].get(field)
                assert t[f'{name}_{field}']==('' if y is None else str(y))
    print(json.dumps({'cases':len(rows),'summary_sha':hash_file(d/'summary.json'),
                      'table_sha':hash_file(d/'cases.csv'),'recomputed':True}),flush=True)

def unit():
    assert cell(15,13999,100)=='off-above-guarantee'
    assert cell(15,10038,99)=='off-above-guarantee' and cell(15,10037,99) is None
    assert cell(20,6000,10)=='off-short' and cell(20,6001,10) is None
    assert cell(6,16005,99) is None and cell(6,16006,99)=='off-K6-active'
    assert cell(14,64000,10000)=='off-mid-K'
    assert cell(15,14000,10)=='K0-T0-D0' and cell(16,23999,99)=='K0-T0-D0'
    assert cell(17,24000,100)=='K1-T1-D1' and cell(20,64000,10000)=='K2-T1-D2'
    meta=[]
    for k in (15,17,19):
        for t in (14000,24000):
            for d in (10,100,1000):
                x=dict(K=k,T=t,D=d,ordinal=len(meta))
                meta += [x, dict(x,ordinal=-1)]
    meta += [dict(K=k,T=t,D=101,ordinal=37) for k,t in ((20,6000),(18,10038),(14,14000),(6,16006))]
    z=select(meta)
    assert [r['id'] for r in z]==list(ORDER) and all(r['ordinal']!=-1 for r in z)
    assert len({seed(i) for i in range(2*BLOCK)})==2*BLOCK
    old=dict(status='official+bfs+bits',cost=100,pours=1010,ops=3000,error=49,material=50,out_sha=h(b'a'))
    main=[dict(x,incumbent=old,q16=dict(old,status='official+exact',cost=95,error=44,P=23)) for x in z[:N_MAIN]]
    off=[dict(x,incumbent=old,q16=unchanged(old,b'a')) for x in z[N_MAIN:]]
    assert summary(main+off)['structural_gate_open']
    assert not summary(main+off[:-1])['structural_gate_open']
    assert not summary(main[:-1]+off)['structural_gate_open']
    bad=dict(main[0],q16={'status':'body-capacity-unavailable'})
    x=summary([bad]+main[1:]+off)
    assert not x['structural_gate_open'] and x['main']['feasibility']['old_only']==1
    bad=dict(main[0],q16=dict(main[0]['q16'],cost=106,error=55))
    x=summary([bad]+main[1:]+off)
    assert x['main']['maximum_deterioration_exact']=='3/50' and not x['structural_gate_open']
    assert unchanged(old,b'b')['status']=='invalid-guard'
    print('unit OK: public strata, first-occurrence, boundaries, guard bytes, full denominator, tail gate')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('phase',choices=('unit','freeze','capture','compare','readback'))
    p.add_argument('--root',type=Path);p.add_argument('--q16-stage',type=Path);p.add_argument('--dest',type=Path)
    p.add_argument('--manifest-sha');p.add_argument('--capture-sha')
    p.add_argument('--extra-seeds',type=Path,action='append',default=[])
    p.add_argument('--extra-hashes',type=Path,action='append',default=[])
    p.add_argument('--approved-fixed-study',action='store_true')
    a=p.parse_args()
    if a.phase=='unit':
        unit();return
    assert a.dest
    a.dest=a.dest.resolve()
    if a.phase=='readback':
        assert a.manifest_sha and a.capture_sha
        f,e=reload(a);readback(a,f,e);return
    assert a.approved_fixed_study and os.environ.get('AHC048_FIXED_STUDY_LOCK')=='held'
    assert a.root and a.q16_stage and len(os.sched_getaffinity(0))==1
    a.root=a.root.resolve();a.q16_stage=a.q16_stage.resolve()
    m=runtime(a.root,a.q16_stage)
    if a.phase=='freeze':freeze(a,m);return
    assert a.manifest_sha and not a.extra_seeds and not a.extra_hashes
    f,e=reload(a)
    if a.phase=='capture':capture(a,m,f,e);return
    assert a.capture_sha
    compare(a,m,f,e)

if __name__=='__main__':
    main()
