#!/usr/bin/env python3
"""AHC048 q16 Morton gate: immutable pins, separate input freeze, then one matched live pass."""
import argparse
from collections import Counter
import csv
from fractions import Fraction
import hashlib
import json
import os
from pathlib import Path
import re
import resource
import statistics
import subprocess
import sys
import time
import traceback

ORIGIN=0xa04816b19f5ec337
BLOCK=1024
MAX_BLOCKS=3
PERM=('ABD','BDA','DAB','ADB','DBA','BAD')
MAIN=tuple(f'K{k}-T{t}-D{d}' for k in range(3) for t in range(3) for d in range(3))
OFF=('off-short','off-between','off-at-24k','off-long','off-mid-K','off-K6')
ORDER=MAIN+OFF
MAX_WALL=2600000000
GRID_FIELDS=('grid_init','grid_count','grid_prefix','grid_scatter','grid_merge','grid_tile','grid_tile_points',
             'grid_occupied','grid_max_leaf','grid_box','grid_visit','grid_leaves','grid_tile_test','grid_tile_pruned',
             'grid_point','grid_equal_pruned','grid_coincident')
EX=('excluded-seeds.txt','excluded-input-sha256.txt','excluded-canonical-sha256.txt')
PINS={
    'old':'61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490',
    'old_source':'c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919',
    'gen':'03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72',
    'vis':'8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102',
    'bfs':'da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906',
    'bits':'b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e',
    # The two binary pins were added only after the fixed, untimed proof finished.
    'candidate':'3d941c9128619216cc116c78a22994f48da146bd7a21c860f8d9314ea8ab0cbb',
    'candidate_source':'5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4',
    'probe':'04e376e4b74288e087af781e3ba1a72a78beffae24e5812b38aff0cecab50f9f',
    'probe_source':'c959f6a7fdb6b0f9806ae02e4b1eb49eb0bacda720777012353e36d1aa7699d5',
    'toy':'ea40fe83f23286633bfded9571c9f5d0c2738139224e999d75a414cb310adac0',
    'known':'2df0c2820e373774084e20d5f6e0575d7fe65a784ad64453de6732c75f5ff76d',
    'modes':'99463ac4ac5701670cae14366ea4daed605e727b635d14a9498546711b5dc520',
    'compare':'3330c5fd2a49bc8dd16c1412b4f9eadb9e5d7409e29519cff789191df899966c',
    'cuts':'c52c772f58ffd401fd02a51f2fc660f9bdca349ef16d0d18cf9736297880c4f9',
}
def h(data):return hashlib.sha256(data).hexdigest()
def hf(path):return h(path.read_bytes())
def j(path):return json.loads(path.read_bytes())
def put(p,b):
    x=p.with_name('.'+p.name+'.tmp');x.write_bytes(b);x.replace(p)
def dum(p,u):put(p,(json.dumps(u,indent=2,ensure_ascii=False)+'\n').encode())
def tab(p):return list(csv.DictReader(p.read_text().splitlines()))
def cpu():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime
def canonical(raw):return h(b' '.join(raw.split()))
def idi(K,T,D):
    assert 4<=K<=20 and 4000<=T<=64000 and 10<=D<=10000
    if K>=15 and 14000<=T<24000:
        return f'K{(K-15)//2}-T{0 if T<16000 else 1 if T<20000 else 2}-D{0 if D<100 else 1 if D<1000 else 2}'
    if K>=15 and T<=6000:return OFF[0]
    if K>=15 and 6001<=T<14000:return OFF[1]
    if K>=15 and 24000<=T<28000:return OFF[2]
    if K>=15 and T>=30000:return OFF[3]
    if 7<=K<=14 and T>=14000:return OFF[4]
    if K==6 and T>=16006:return OFF[5]
def first_rows(meta):
    m={}
    for row in meta:
        k=idi(row['K'],row['T'],row['D'])
        if k is not None:m.setdefault(k,row)
    return [dict(m[k],id=k,scope='main' if k in MAIN else 'off') for k in ORDER if k in m]
def seed(n):
    mask=(1<<64)-1
    x=(ORIGIN+(n+1)*0x9e3779b97f4a7c15)&mask
    x=((x^(x>>30))*0xbf58476d1ce4e5b9)&mask
    x=((x^(x>>27))*0x94d049bb133111eb)&mask
    return x^(x>>31)
def deps(a):
    o,n=a.formal,a.port
    p=dict(old=o/'bin/BD-optin',old_source=o/'src/k6_optin_single.cpp',
        gen=o/'bin/official-gen',vis=o/'bin/official-vis',
        bfs=o/'src/replay.py',bits=o/'src/replay_bits.py',
        candidate=n/'q16_morton_portfolio',candidate_source=n/'q16_morton_single.cpp',
        probe=n/'q16_morton_fixed_probe',probe_source=n/'q16_morton_probe_single.cpp',
        toy=n/'proof-toy/summary.json',known=n/'proof-known/summary.json',modes=n/'proof-modes/summary.json',
        compare=n/'proof-compare/summary.json',cuts=n/'proof-cuts/summary.json')
    assert {k:hf(v) for k,v in p.items()}==PINS
    return p

def exclusions(root,expected):
    m=root/'inventory.json'
    assert hf(m)==expected
    q=j(m)
    assert q['selection_rules_unchanged'] and q['base_prior_references']==dict(q19_issued=1024,q16_fixed_issued=512)
    assert q['old_q16_medium']['issued_added']==2048
    assert q['old_q16_medium']['issued_sha']=='1fa9201104385ea1a21a89348f79d426b16798fe73ce4ebe1bcc749d13372c5b'
    data=[(root/x).read_bytes() for x in EX]
    assert all(h(b)==q['sets'][x]['sha256'] for x,b in zip(EX,data,strict=True))
    S=set(int(x) for x in data[0].split())
    H,C=(set(x.decode() for x in b.split()) for b in data[1:])
    assert len(S)>=12678 and len(H)>=7699 and len(C)>=7490
    assert tuple(map(len,(S,H,C)))==tuple(q['sets'][x]['n'] for x in EX)
    assert all(0<=v<2**64 for v in S)
    assert all(re.fullmatch('[0-9a-f]{64}',v) for v in H|C)
    return S,H,C,data

def command(args,d,name,watch,raw=None):
    args=list(map(str,args))
    try:
        r=subprocess.run(args,cwd=d,input=raw,capture_output=True,check=False,timeout=watch)
    except subprocess.TimeoutExpired as x:
        put(d/(name+'.out'),x.stdout or b'');put(d/(name+'.err'),x.stderr or b'')
        raise RuntimeError('operational timeout: '+name) from x
    put(d/(name+'.out'),r.stdout);put(d/(name+'.err'),r.stderr)
    assert r.returncode==0,(name,r.returncode)
    return r.stdout,r.stderr

def freeze(a,pts):
    a.dest.mkdir(exist_ok=False);d=a.dest/'frozen';d.mkdir()
    S,H,C,ex=exclusions(a.exclusion,a.exclusion_sha)
    for k,v in zip(EX,ex,strict=True):put(d/k,v)
    put(d/'inventory.json',(a.exclusion/'inventory.json').read_bytes())
    (d/'cases').mkdir()
    streams=[];all_meta=[]
    try:
        for b in range(MAX_BLOCKS):
            s=[(i,seed(i)) for i in range(b*BLOCK,(b+1)*BLOCK) if seed(i) not in S]
            f=d/f'seeds{b}.txt'
            put(f,''.join(f'{y}\n' for _,y in s).encode())
            raw,_=command((pts['gen'],'-v',f,'-d',d/f'gen{b}'),d,f'g{b}',20)
            p=d/f'meta{b}.csv';put(p,raw)
            block=tab(p);assert len(block)==len(s)
            for k,(z,(i,se)) in enumerate(zip(block,s,strict=True)):
                assert z['file']==f'{k:04d}' and int(z['seed'])==se
                all_meta.append(dict(K=int(z['K']),T=int(z['T']),D=int(z['D']),
                    seed=se,index=i,source=f'gen{b}/{k:04d}.txt'))
            streams.append(dict(block=b,n=len(s),seeds_sha=hf(f),metadata_sha=h(raw)))
            if len(first_rows(all_meta))==len(ORDER):break
        selected=first_rows(all_meta)
        seen=set();canon=set();bad=[];rows=[]
        for i,x in enumerate(selected):
            q=(d/x['source']).read_bytes()
            sha,cs=h(q),canonical(q)
            if sha in H or sha in seen or cs in C or cs in canon:bad.append(x['id'])
            seen.add(sha);canon.add(cs)
            assert tuple(map(int,q.splitlines()[0].split()))==(20,x['K'],1000,x['T'],x['D'])
            rp=f'cases/{x["id"]}.txt';put(d/rp,q)
            rows.append(dict(x,input_sha=sha,canonical_sha=cs,file=rp,order=PERM[i%len(PERM)]))
        miss=[x for x in ORDER if not any(y['id']==x for y in rows)]
        full=dict(status='frozen' if not bad and not miss else 'unjudged',
            seed_origin=hex(ORIGIN),max_block=MAX_BLOCKS,block_size=BLOCK,
            streams=streams,runner_sha=hf(Path(__file__)),register_sha=a.register_sha,
            exclusion_sha=a.exclusion_sha,runtime=PINS,rows=rows,missing=miss,collision=bad)
        dum(d/'manifest.json',full)
        sha=hf(d/'manifest.json')
        put(d/'manifest.sha256',f'{sha}  manifest.json\n'.encode())
        print(f'PRE-SCORE FREEZE {len(rows)}/33 {sha} {full["status"]}',flush=True)
        if full['status']!='frozen':raise RuntimeError('input collision or stratum shortage, no replacement')
    except Exception as e:
        dum(d/'FAILED.json',dict(error=repr(e),rest='no rerun, no score'))
        raise

def string_trace(eb,name,required=False):
    got=[line.split()[1:] for line in eb.decode().splitlines() if line.startswith(name+' ')]
    if not got and not required:return None
    assert len(got)==1,(name,len(got))
    return dict(zip(got[0][::2],got[0][1::2],strict=True))
def one(p,d,arm,row,data,bfs,bits):
    t0=time.monotonic_ns();c0=cpu()
    mode={'A':'k6-portfolio','B':'q16-shadow','D':'q16-portfolio'}[arm]
    r={'arm':arm,'mode':mode}
    errors=[]
    try:
        args=[p['old' if arm=='A' else 'candidate'],mode,'0']
        x=subprocess.run(list(map(str,args)),input=data,capture_output=True,timeout=2.85,check=False)
        r['exit']=x.returncode
    except subprocess.TimeoutExpired as e:
        x=e;r['exit']='timeout'
    r['wall_ns']=time.monotonic_ns()-t0;r['cpu_s']=cpu()-c0
    raw=x.stdout or b'';eb=x.stderr or b''
    put(d/'solver.out',raw);put(d/'solver.err',eb)
    r.update(output_sha=h(raw),stderr_sha=h(eb))
    if r['exit']!=0:errors.append(('solver',r['exit']))
    if r['wall_ns']>MAX_WALL:errors.append(('wall',r['wall_ns']))
    if r['exit']==0:
        try:
            inp=d.parent/'input.txt';out=d/'solver.out'
            a,b=command((p['vis'],inp,out),d,'judge',12)
            z=re.fullmatch(rb'Score = (\d+)\s*',a)
            assert z and int(z[1])>0
            score=int(z[1]);f=bfs(data,raw);g=bits(data,raw)
            assert f[:3]==g[:3] and score==f[0]
            V,O=f[1:3];M=row['D']*(V-1000);E=score-1-M
            assert V>=1000 and 1000+V<=O<=row['T'] and E>=0
            assert string_trace(eb,'TRACE048',True)['fixed']=='0'
            old=string_trace(eb,'RUN048',True)
            k4=string_trace(eb,'K4DUAL',True);k5=string_trace(eb,'K5PILOT')
            k6=string_trace(eb,'K6PILOT')
            assert k4['arm']=='3' and k4['applicable']==k4['chosen']=='0' and k5 is None
            assert bool(k6)==(row['id']=='off-K6')
            if k6 is not None:assert k6['arm']=='2'
            old_cost=int((k6 if k6 else old)['actual'])
            q=string_trace(eb,'Q16MEDIUM')
            assert bool(q)==(arm!='A' and row['scope']=='main')
            if q:
                assert q['arm']=={'B':'1','D':'2'}[arm] and int(q['old'])==old_cost
                ready=q['ready']=='1'
                assert ready==(q['stop']=='complete')
                assert all(g in q and int(q[g])>=0 for g in GRID_FIELDS)
                k=row['K'];mesh=k+15*k*(k-1)//2+105*k*(k-1)*(k-2)//6
                assert int(q['grid_count'])<=mesh and int(q['grid_scatter'])<=mesh
                assert int(q['grid_prefix'])<=32768 and int(q['grid_occupied'])<=32768
                if ready:
                    assert int(q['grid_count'])==int(q['grid_scatter'])==int(q['mesh'])==mesh
                    assert q['unique']=='0' and q['grid_prefix']=='32768'
                    assert int(q['grid_box'])>=1000 and int(q['grid_point'])>=1000*k
                if ready:
                    assert q['done']=='1000' and q['score']==q['lower']==q['upper']
                    assert 0<=int(q['P'])==int(q['B'])<=min(23,row['K']+3)
                    assert 1000<=int(q['V'])<=1019 and int(q['O'])<=10038
                take=arm=='D' and ready and int(q['score'])<old_cost
                assert int(q['chosen'])==take
                assert score==int(q['actual'])==(int(q['score']) if take else old_cost)
                if take:assert (int(q['V']),int(q['O']))==(V,O)
            else:assert score==old_cost
            r.update(cost=score,pours=V,ops=O,material=M,error=E,raw_error=f[-1],orig=old_cost,
                     official_sha=h(a),q16=q,orig_complete=int(string_trace(eb,'TRACE048',True)['completed']),
                     original_k6_active=bool(k6),legal=True)
            (d/'vis.html').unlink(missing_ok=True)
        except Exception as e:
            errors.append(('official-or-independent',repr(e)));traceback.print_exc()
    r['status']='ok' if not errors else 'fail'
    r['errors']=errors;dum(d/'result.json',r)
    return r

def pair(rows,control):
    q=[]
    for x in rows:
        r=x['arms']
        if r[control]['status']!=r['D']['status'] or r[control]['status']!='ok':continue
        a,b=r[control]['cost'],r['D']['cost']
        q.append((a-b,Fraction(a-b,a),x['id']))
    V=[v for v,_,_ in q];R=[v for _,v,_ in q]
    worst=min(R) if q else None
    med=statistics.median(R) if q else None
    without_abs=sum(V)-max(V) if q else None
    without_rel=sum(R)-max(R) if q else None
    return dict(valid=len(q),wins=sum(v>0 for v in V),ties=V.count(0),losses=sum(v<0 for v in V),
        absolute_gain=sum(V),gain_without_max=without_abs,ratio_without_max=str(without_rel) if q else None,
        med=str(med) if q else None,worst=str(worst) if q else None,
        med_float=float(med) if q else None,worst_float=float(worst) if q else None,
        max_bad_ids=[k for _,r,k in q if worst==r])
def completion(m):
    keys=('K0','K1','K2')
    out={}
    for a in 'BD':
        g={(r['id']):(r['arms'][a].get('q16') or {}) for r in m}
        c=Counter(q.get('stop','no-checked-trace') for q in g.values())
        high=[x for x in m if x['K']>=17]
        ready=sum(g[x['id']].get('ready')=='1' for x in high)
        chosen=sum(g[x['id']].get('chosen')=='1' for x in high)
        batches={k:dict(n=sum(x.startswith(k+'-') for x in g),
                        complete=sum(x.startswith(k+'-') and q.get('ready')=='1' for x,q in g.items()),
                        chosen=sum(x.startswith(k+'-') and q.get('chosen')=='1' for x,q in g.items())) for k in keys}
        out[a]=dict(denominator=27,processed=len(m),complete=c['complete'],
                    high_K_complete=ready,high_K_selected=chosen,high_K_denominator=18,high_K_processed=len(high),
                    phase_stops=dict(c),by_K=batches,grid_counters={
                        k:sum(int(q.get(k,0)) for q in g.values()) for k in GRID_FIELDS})
    return dict(arms=out,required_in_each_high_K=15,
        throughput_signal=all(out[a]['high_K_processed']==18 and out[a]['high_K_complete']>=15 for a in 'BD'))

def stats(done,protocol_errors):
    m=[x for x in done if x['scope']=='main'];off=[x for x in done if x['scope']=='off']
    arm_counts={k:Counter(r['arms'][k]['status'] for r in done) for k in 'ABD'}
    part={x:{a:pair([z for z in m if x in z['id'].split('-')],a) for a in 'AB'}
          for x in ('K0','K1','K2','T0','T1','T2','D0','D1','D2')}
    comp={a:pair(m,a) for a in 'AB'}
    def full(r):
        return (r['valid']==27 and r['wins']>=14 and Fraction(r['med'])>=Fraction(3,100)
                and Fraction(r['worst'])>=-Fraction(2,100) and r['gain_without_max']>0 and
                Fraction(r['ratio_without_max'])>0)
    def u(r):return r['valid']==9 and r['wins']>=5 and Fraction(r['med'])>0
    pass_gate=(len(done)==33 and len(m)==27 and len(off)==6 and not protocol_errors
        and all(d['ok']==33 for d in arm_counts.values()) and all(full(comp[a]) and u(part['T2'][a]) for a in 'AB'))
    return dict(expected_cases=33,expected_arms=99,processed=len(done),processed_main=len(m),processed_off=len(off),
        all_status=arm_counts,protocol_errors=protocol_errors,pair_main=comp,pair_layers=part,
        pair_off={a:pair(off,a) for a in 'AB'},
        complete_candidate={a:sum((x['arms'][a].get('q16') or {}).get('ready')=='1' for x in m) for a in 'BD'},
        selected=sum((x['arms']['D'].get('q16') or {}).get('chosen')=='1' for x in m),
        max_wall_ns={a:max((x['arms'][a]['wall_ns'] for x in done),default=None) for a in 'ABD'},
        pass_gate=pass_gate,grid_completion=completion(m),formal_opened=False)

def run(a,p):
    f=a.dest/'frozen';d=a.dest/'scored'
    assert hf(f/'manifest.json')==a.manifest_sha
    m=j(f/'manifest.json')
    assert m['status']=='frozen' and not m['missing'] and not m['collision']
    assert m['runtime']==PINS and m['runner_sha']==hf(Path(__file__)) and m['register_sha']==a.register_sha
    assert [r['id'] for r in m['rows']]==list(ORDER) and len({r['seed'] for r in m['rows']})==33
    assert hf(f/'inventory.json')==m['exclusion_sha']
    S,H,C,_=exclusions(f,m['exclusion_sha'])
    ss=set();cc=set();cases=[]
    for i,r in enumerate(m['rows']):
        z=(f/r['file']).read_bytes();sha,cs=h(z),canonical(z)
        assert r['order']==PERM[i%6] and sha==r['input_sha'] and cs==r['canonical_sha']
        assert r['seed'] not in S and sha not in H|ss and cs not in C|cc
        assert r['id']==idi(r['K'],r['T'],r['D'])
        ss.add(sha);cc.add(cs);cases.append((r,z))
    d.mkdir(exist_ok=False)
    sys.path.insert(0,str(p['bfs'].parent))
    from replay import replay
    from replay_bits import replay_bits
    rows=[];err=[]
    dum(d/'STATUS.json',dict(completed=0,manifest_sha=a.manifest_sha))
    for r,data in cases:
        sub=d/r['id'];sub.mkdir()
        put(sub/'input.txt',data)
        arms={}
        for arm in r['order']:
            loc=sub/arm;loc.mkdir()
            arms[arm]=one(p,loc,arm,r,data,replay,replay_bits)
        b,c=(arms[x].get('q16') for x in 'BD')
        if b and c and b['ready']==c['ready']=='1':
            cols=('recipe','output','P','B','O','V','score','lower','upper','charge','polls',*GRID_FIELDS)
            if any(b[k]!=c[k] for k in cols):err.append((r['id'],'complete_shadow_mismatch'))
        rows.append(dict(r,arms=arms))
        dum(sub/'result.json',rows[-1])
        dum(d/'STATUS.json',dict(completed=len(rows),manifest_sha=a.manifest_sha,last=r['id']))
        print('MATCH',len(rows),r['id'],r['order'],*(arms[k]['status'] for k in 'ABD'),flush=True)
    z=stats(rows,err)
    z.update(manifest_sha=a.manifest_sha,register_sha=a.register_sha)
    dum(d/'summary.json',z)
    print('GATE',z['pass_gate'],hf(d/'summary.json'),flush=True)

def unit():
    m=[]
    for k in (15,17,19):
        for t in (14000,16000,20000):
            for d in (10,100,1000):
                r=dict(K=k,T=t,D=d,probe='first')
                m.extend((r,dict(r,probe='second')))
    m.extend(dict(K=k,T=t,D=10,probe='first') for k,t in ((15,6000),(15,6001),(15,24000),
                                                        (15,30000),(14,14000),(6,16006)))
    rows=first_rows(m)
    assert [r['id'] for r in rows]==list(ORDER) and all(x['probe']=='first' for x in rows)
    assert idi(20,16000,1000)=='K2-T1-D2' and idi(20,23999,1000)=='K2-T2-D2'
    assert idi(15,27999,10)==OFF[2] and idi(15,28000,10) is None
    assert len({seed(i) for i in range(BLOCK*MAX_BLOCKS)})==BLOCK*MAX_BLOCKS
    all0=[dict(r,arms={a:dict(status='ok',cost=100 if a!='D' else 95,wall_ns=2,q16=None)
                       for a in 'ABD'}) for r in rows]
    assert stats(all0,[])['pass_gate']
    assert not stats(all0[:-1],[])['pass_gate']
    assert not stats(all0,[])['grid_completion']['throughput_signal']
    # Logical completion thresholds do not replace the unchanged quality gate.
    for z in all0[:27]:
        for arm in 'BD':
            if z['K']>=17:
                z['arms'][arm]['q16']={'stop':'complete','ready':'1','chosen':'0'}
    assert stats(all0,[])['grid_completion']['throughput_signal']
    assert stats(all0,[])['grid_completion']['arms']['D']['high_K_complete']==18
    sl=[r for r in all0 if '-T2-' in r['id']]
    for r in sl:r['arms']['D']['cost']=100
    assert not stats(all0,[])['pass_gate']
    print('unit: Morton stream, same 27+6 and upper-T quality gates, separate high-K completion diagnostic')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('phase',choices=('unit','freeze','run'))
    for k in ('dest','formal','port','exclusion','register'):
        p.add_argument('--'+k,type=Path)
    p.add_argument('--manifest-sha');p.add_argument('--exclusion-sha')
    p.add_argument('--parent-go',action='store_true')
    a=p.parse_args()
    if a.phase=='unit':unit();return
    assert a.parent_go and os.environ.get('AHC048_MEDIUM_MATCH_LOCK')=='held'
    assert len(os.sched_getaffinity(0))==1
    for name in ('dest','formal','port','register'):
        setattr(a,name,getattr(a,name).resolve())
    a.register_sha=hf(a.register)
    pts=deps(a)
    if a.phase=='freeze':
        assert a.exclusion and a.exclusion_sha and not a.manifest_sha
        a.exclusion=a.exclusion.resolve()
        freeze(a,pts)
    else:
        assert a.manifest_sha and not a.exclusion and not a.exclusion_sha
        run(a,pts)
if __name__=='__main__':main()
