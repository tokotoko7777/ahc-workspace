#!/usr/bin/env python3
"""Read finished Morton q16 results. No generation, scoring, or subprocesses."""
import argparse
from collections import Counter
import csv
from fractions import Fraction
import hashlib
import json
import math
from pathlib import Path
import re
import statistics

MORTON_SOURCE='5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4'
ORIGIN=0xa04816b19f5ec337
READY_PINS=('3d941c9128619216cc116c78a22994f48da146bd7a21c860f8d9314ea8ab0cbb',
            '04e376e4b74288e087af781e3ba1a72a78beffae24e5812b38aff0cecab50f9f')
GRID=('grid_init','grid_count','grid_prefix','grid_scatter','grid_merge','grid_tile','grid_tile_points',
      'grid_occupied','grid_max_leaf','grid_box','grid_visit','grid_leaves','grid_tile_test','grid_tile_pruned',
      'grid_point','grid_equal_pruned','grid_coincident')
K=(15,16,17,18,19,20)
MO=('ABD','BDA','DAB','ADB','DBA','BAD')
ARMS=('A','B','D')
OFF=('off-short','off-between','off-at-24k','off-long','off-mid-K','off-K6')
MAIN=tuple(f'K{k}-T{t}-D{d}' for k in range(3) for t in range(3) for d in range(3))
ORDER=MAIN+OFF
KEYS=('excluded-seeds.txt','excluded-input-sha256.txt','excluded-canonical-sha256.txt')

def hs(b):return hashlib.sha256(b).hexdigest()
def sha(p):return hs(p.read_bytes())
def J(p):return json.loads(p.read_bytes())
def csvrows(p):return list(csv.DictReader(p.read_text().splitlines()))
def norm(b):return hs(b' '.join(b.split()))
def seed(i):
    z=(ORIGIN+(i+1)*0x9e3779b97f4a7c15)%(1<<64)
    z=((z^(z>>30))*0xbf58476d1ce4e5b9)%(1<<64)
    z=((z^(z>>27))*0x94d049bb133111eb)%(1<<64)
    return z^(z>>31)
def cell(k,t,d):
    if k in K and 14000<=t<=23999:
        a=0 if k<=16 else 1 if k<=18 else 2
        b=0 if t<=15999 else 1 if t<=19999 else 2
        c=0 if d<=99 else 1 if d<=999 else 2
        return f'K{a}-T{b}-D{c}'
    if k in K and t<=6000:return OFF[0]
    if k in K and 6001<=t<=13999:return OFF[1]
    if k in K and 24000<=t<=27999:return OFF[2]
    if k in K and t>=30000:return OFF[3]
    if 7<=k<=14 and t>=14000:return OFF[4]
    if k==6 and t>=16006:return OFF[5]
    return None

def selection(run,manifest,issued_ledger,issued_sha):
    f=run/'frozen'
    assert sha(f/'manifest.json')==manifest
    x=J(f/'manifest.json')
    assert x['status']=='frozen' and not x['missing'] and not x['collision']
    assert x['seed_origin']==hex(ORIGIN) and x['block_size']==1024 and x['max_block']==3
    assert (x['runtime']['candidate'],x['runtime']['probe'])==READY_PINS and x['runtime']['candidate_source']==MORTON_SOURCE
    e=J(f/'inventory.json')
    assert sha(f/'inventory.json')==x['exclusion_sha']
    assert e['base_prior_references']==dict(q19_issued=1024,q16_fixed_issued=512)
    assert e['old_q16_medium']['issued_added']==2048
    assert e['old_q16_medium']['issued_sha']=='1fa9201104385ea1a21a89348f79d426b16798fe73ce4ebe1bcc749d13372c5b'
    for n in KEYS:assert sha(f/n)==e['sets'][n]['sha256']
    S={int(n) for n in (f/KEYS[0]).read_text().split()}
    H=set((f/KEYS[1]).read_text().split());C=set((f/KEYS[2]).read_text().split())
    assert len(S)>=12678 and len(H)>=7699 and len(C)>=7490
    issued=[];picked={}
    for b,u in enumerate(x['streams']):
        assert u['block']==b and len(picked)<33
        z=f/f'seeds{b}.txt';p=f/f'meta{b}.csv'
        assert sha(z)==u['seeds_sha'] and sha(p)==u['metadata_sha']
        expected=[(i,seed(i)) for i in range(b*1024,(b+1)*1024) if seed(i) not in S]
        assert [a for _,a in expected]==[int(c) for c in z.read_text().split()]
        rows=csvrows(p);assert len(rows)==u['n']==len(expected)
        for i,(w,(idx,s)) in enumerate(zip(rows,expected,strict=True)):
            assert int(w['seed'])==s and w['file']==f'{i:04d}'
            a=(int(w['K']),int(w['T']),int(w['D']))
            name=cell(*a);r=f'gen{b}/{i:04d}.txt'
            issued.append((s,*a,r,idx))
            if name is not None:picked.setdefault(name,(s,*a,r,idx))
    assert len(issued)==len({s for s,*_ in issued})<=3072
    assert 1<=len(x['streams'])<=3 and len(picked)==len(x['rows'])==33
    if issued_ledger:
        assert issued_sha and sha(issued_ledger)==issued_sha
        q=J(issued_ledger) if issued_ledger.suffix=='.json' else csvrows(issued_ledger)
        if isinstance(q,dict):
            q=q.get('rows',q.get('entries',q.get('issued')))
        assert len(q)==len(issued)
        for row,v in zip(q,issued,strict=True):
            assert (int(row['seed']),int(row['K']),int(row['T']),int(row['D']),row['source'],int(row['index']))==v
        by={int(row['seed']):(row['input_sha'],row['canonical_sha']) for row in q}
        assert all(by[z['seed']]==(z['input_sha'],z['canonical_sha']) for z in x['rows'])
    seen=set();canon=set()
    for i,r in enumerate(x['rows']):
        k=r['id']
        assert ORDER[i]==k and r['order']==MO[i%6]
        assert (r['seed'],r['K'],r['T'],r['D'],r['source'],r['index'])==picked[k]
        assert r['scope']==('main' if k in MAIN else 'off')
        raw=(f/r['file']).read_bytes();a,b=hs(raw),norm(raw)
        assert a not in seen|H and b not in canon|C
        assert (a,b)==(r['input_sha'],r['canonical_sha'])
        assert tuple(map(int,raw.splitlines()[0].split()))==(20,r['K'],1000,r['T'],r['D'])
        assert raw==(f/r['source']).read_bytes()
        seen.add(a);canon.add(b)
    return x,dict(issued=len(issued),selected=33,raw_sha_distinct=True,canonical_sha_distinct=True,
                  exclusion_counts=[len(S),len(H),len(C)],all_issued_ledger_checked=bool(issued_ledger))

def trace(raw,key,allow=False):
    a=[s.split()[1:] for s in raw.decode().splitlines() if s.startswith(key+' ')]
    if allow and not a:return None
    assert len(a)==1
    r=dict(zip(a[0][0::2],a[0][1::2],strict=True))
    assert len(r)*2==len(a[0]);return r

def raw_ops(ob,K):
    rows=ob.splitlines()
    p=Counter()
    assert len(rows)>=39
    for i,x in enumerate(rows[:39]):
        y=x.split();assert len(y)==(19 if i<20 else 20) and all(z in (b'0',b'1') for z in y)
    for line in rows[39:]:
        a=tuple(map(int,line.split()))
        c,r,i=a[:3]
        assert 0<=r<20 and 0<=i<20
        if c==1:assert len(a)==4 and 0<=a[3]<K
        elif c==4:
            assert len(a)==5 and 0<=a[3]<20 and 0<=a[4]<20 and abs(a[3]-r)+abs(a[4]-i)==1
        else:assert c in (2,3) and len(a)==3
        p[c]+=1
    return p

def arm(s,case,d,a):
    row=J(d/'result.json')
    assert s==row and row['arm']==a and row['mode']=={'A':'k6-portfolio','B':'q16-shadow','D':'q16-portfolio'}[a]
    ob=(d/'solver.out').read_bytes();eb=(d/'solver.err').read_bytes()
    assert hs(ob)==s['output_sha'] and hs(eb)==s['stderr_sha']
    t=s['wall_ns'];assert isinstance(t,int) and t>0
    ok=s['status']=='ok'
    assert ok==(not s['errors'])
    if ok:
        assert s['exit']==0 and t<=2600000000 and s['legal']
    if not s.get('legal'):return row
    sc=s['cost']
    v=(d/'judge.out').read_bytes()
    assert re.fullmatch(rb'Score = ([0-9]+)\s*',v) and int(v.split()[-1])==sc
    assert hs(v)==s['official_sha']
    c=raw_ops(ob,case['K']);V=c[1];O=sum(c.values());M=case['D']*(V-1000)
    assert c[2]==1000 and V>=1000 and O<=case['T']
    assert (V,O,M)==(s['pours'],s['ops'],s['material'])
    assert s['error']==sc-1-M==math.floor(10000*s['raw_error']+.5)>=0
    t=trace(eb,'TRACE048')
    assert t['fixed']=='0' and int(t['completed'])==s['orig_complete']
    orig=int(trace(eb,'RUN048')['actual'])
    k4=trace(eb,'K4DUAL')
    assert k4['applicable']=='0' and trace(eb,'K5PILOT',True) is None
    k6=trace(eb,'K6PILOT',True)
    if k6 is not None:orig=int(k6['actual'])
    assert bool(k6)==s['original_k6_active']==(case['id']=='off-K6')
    assert orig==s['orig']
    q=trace(eb,'Q16MEDIUM',True)
    assert q==s['q16']
    assert bool(q)==(a!='A' and case['scope']=='main')
    if q is None:
        assert sc==orig
    else:
        assert q['arm']==('1' if a=='B' else '2') and orig==int(q['old'])
        ready=q['ready']=='1'
        assert ready==(q['stop']=='complete') and all(k in q and int(q[k])>=0 for k in GRID)
        K=case['K'];mesh=K+15*math.comb(K,2)+105*math.comb(K,3)
        assert int(q['grid_count'])<=mesh and int(q['grid_scatter'])<=mesh
        if ready:
            assert int(q['grid_count'])==int(q['grid_scatter'])==int(q['mesh'])==mesh
            assert q['unique']=='0' and q['grid_prefix']=='32768'
            assert int(q['grid_box'])>=1000 and int(q['grid_point'])>=1000*K
        if ready:
            assert q['done']=='1000' and q['score']==q['lower']==q['upper']
            assert 0<=int(q['B'])==int(q['P'])<=min(case['K']+3,23)
            assert 1000<=int(q['V'])<=1019 and int(q['O'])<=10038
        take=(a=='D' and ready and int(q['score'])<orig)
        assert bool(int(q['chosen']))==take
        assert sc==int(q['actual'])==(int(q['score']) if take else orig)
        if take:assert (O,V)==(int(q['O']),int(q['V']))
    return row

def compare(rows,a,b='D'):
    t=[]
    for case in rows:
        u,v=(case['arms'][k] for k in (a,b))
        if u['status']!='ok' or v['status']!='ok':continue
        t.append((case['id'],u,v,u['cost']-v['cost'],Fraction(u['cost']-v['cost'],u['cost'])))
    a0=[z[3] for z in t];r0=[z[4] for z in t]
    if not t:
        return dict(n=0,wins=0,ties=0,losses=0)
    worst=min(r0);med=statistics.median(r0)
    v=dict(n=len(t),wins=sum(x>0 for x in a0),ties=a0.count(0),losses=sum(x<0 for x in a0),
        d=sum(a0),med=str(med),worst=str(worst),med_pct=float(med)*100,worst_pct=float(worst)*100,
        without=sum(a0)-max(a0),without_ratio=str(sum(r0)-max(r0)),
        worst_ids=[k for k,*_,x in t if x==worst])
    v['parts']={name:{k:sum(x[i][k] for x in t) for k in ('cost','material','error','pours','ops','orig_complete')}
                for name,i in ((a,1),(b,2))}
    return v

def same_summary(a,b):
    assert (a['n'],a['wins'],a['ties'],a['losses'])==(b['valid'],b['wins'],b['ties'],b['losses'])
    if a['n']:
        assert (a['d'],a['med'],a['worst'],a['without'],a['without_ratio'],a['worst_ids'])==(
            b['absolute_gain'],b['med'],b['worst'],b['gain_without_max'],b['ratio_without_max'],b['max_bad_ids'])

def audit(a):
    sc=a.run/'scored';done=sc/'STATUS.json';sf=sc/'summary.json'
    # Refuse to read any output/score while the one-off runner is in progress.
    assert a.parent_done and done.is_file() and sf.is_file()
    assert (u:=J(done))['completed']==33 and u['manifest_sha']==a.manifest_sha
    x,receipts=selection(a.run,a.manifest_sha,a.issued_ledger,a.issued_sha)
    g=J(sf)
    assert g['register_sha']==x['register_sha'] and g['manifest_sha']==a.manifest_sha
    assert g['expected_cases']==g['processed']==33 and g['expected_arms']==99 and not g['formal_opened']
    assert g['processed_main']==27 and g['processed_off']==6
    result=[];errors=[];counts={k:Counter() for k in ARMS}
    for q in x['rows']:
        s=sc/q['id'];row=J(s/'result.json')
        assert all(row[k]==v for k,v in q.items())
        assert hs((s/'input.txt').read_bytes())==q['input_sha']
        values={k:arm(row['arms'][k],q,s/k,k) for k in row['order']}
        for k,z in values.items():counts[k][z['status']]+=1
        v,w=(values[k].get('q16') for k in 'BD')
        if v and w and v['ready']==w['ready']=='1':
            z=('recipe','output','P','B','O','V','score','lower','upper','charge','polls',*GRID)
            if any(v[k]!=w[k] for k in z):errors.append([q['id'],'complete_shadow_mismatch'])
        result.append(row)
    assert counts==g['all_status'] and errors==g['protocol_errors']
    m=[r for r in result if r['scope']=='main'];off=[r for r in result if r['scope']=='off']
    pair={a:compare(m,a) for a in 'AB'}
    offpair={a:compare(off,a) for a in 'AB'}
    for ctrl in 'AB':
        same_summary(pair[ctrl],g['pair_main'][ctrl]);same_summary(offpair[ctrl],g['pair_off'][ctrl])
    parts={}
    for key in ('K0','K1','K2','T0','T1','T2','D0','D1','D2'):
        args=[r for r in m if key in r['id'].split('-')]
        parts[key]={a:compare(args,a) for a in 'AB'}
        for ctrl in 'AB':same_summary(parts[key][ctrl],g['pair_layers'][key][ctrl])
    def full(r):
        if r['n']!=27:return False
        return (r['wins']>=14 and Fraction(r['med'])>=Fraction(3,100)
            and Fraction(r['worst'])>=-Fraction(2,100) and r['without']>0 and Fraction(r['without_ratio'])>0)
    def upper(r):
        return r['n']==9 and r['wins']>=5 and Fraction(r['med'])>0
    core_gate={a:full(pair[a]) for a in 'AB'}
    tail_gate={a:upper(parts['T2'][a]) for a in 'AB'}
    gate=(all(r['ok']==33 for r in counts.values()) and not errors
          and all(core_gate.values()) and all(tail_gate.values()))
    assert gate==g['pass_gate']
    stages={a:Counter((r['arms'][a].get('q16') or {}).get('stop','unavailable') for r in m) for a in 'BD'}
    high={}
    for ctrl in 'BD':
        assert stages[ctrl]['complete']==g['complete_candidate'][ctrl]
        hi=[r for r in m if r['K']>=17]
        y=[r['arms'][ctrl].get('q16') or {} for r in hi]
        ready=sum(q0.get('ready')=='1' for q0 in y)
        z0=sum(q0.get('chosen')=='1' for q0 in y)
        true=g['grid_completion']['arms'][ctrl]
        assert (ready,z0,len(hi))==(true['high_K_complete'],true['high_K_selected'],true['high_K_processed'])
        allq=[r['arms'][ctrl].get('q16') or {} for r in m]
        assert true['grid_counters']=={z:sum(int(q0.get(z,0)) for q0 in allq) for z in GRID}
        assert true['phase_stops']==stages[ctrl]
        high[ctrl]=ready
    assert len(hi)==18 and g['grid_completion']['required_in_each_high_K']==15
    assert g['grid_completion']['throughput_signal']==all(hi>=15 for hi in high.values())
    selected=[r['id'] for r in m if (r['arms']['D'].get('q16') or {}).get('chosen')=='1']
    assert len(selected)==g['selected']
    walls={a:max(r['arms'][a]['wall_ns'] for r in result) for a in ARMS}
    assert walls==g['max_wall_ns']
    off_q16_legal=all(r['arms'][a].get('legal') and r['arms'][a]['q16'] is None and
                     r['arms'][a]['original_k6_active']==(r['id']=='off-K6') for r in off for a in ARMS)
    nested=[]
    for r in m:
        w=r['arms']['D'].get('q16') or {}
        if w.get('ready')!='1':continue
        nested.append(dict(id=r['id'],K=r['K'],T=r['T'],D=r['D'],P=int(w['P']),
                           chosen=int(w['chosen']),delta_against_same_run_old=int(w['old'])-int(w['actual'])))
    return dict(manifest_sha=a.manifest_sha,summary_sha=sha(sf),inputs=receipts,official_arm_records=counts,
                off_legal_no_candidate=off_q16_legal,core_gate=core_gate,upper_gate=tail_gate,pass_gate=gate,
                median_and_tail=pair,by_axis=parts,off=offpair,compute_shadow_vs_A=compare(m,'A','B'),
                max_wall_ns=walls,stage_counts=stages,high_K_ready=high,throughput_pass=all(c>=15 for c in high.values()),
                candidate_complete_rows=nested,chosen=selected,
                official_2000_opened=False,no_solver_scorer_or_generator_repeated=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('run',type=Path);p.add_argument('--parent-done',action='store_true')
    p.add_argument('--manifest-sha',required=True)
    p.add_argument('--issued-ledger',type=Path);p.add_argument('--issued-sha')
    p.add_argument('--out',type=Path)
    a=p.parse_args()
    assert re.fullmatch('[0-9a-f]{64}',a.manifest_sha) and bool(a.issued_ledger)==bool(a.issued_sha)
    z=audit(a)
    payload=json.dumps(z,ensure_ascii=False,indent=2)+'\n'
    if a.out:
        with a.out.open('x') as f:f.write(payload)
    print(payload,end='')
if __name__=='__main__':main()
