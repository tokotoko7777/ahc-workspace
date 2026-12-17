#!/usr/bin/env python3
"""Independent read-back of frozen q19 run, no new gen/replay or score calls."""
import argparse
import csv
import hashlib
import json
from collections import Counter, defaultdict
from pathlib import Path
import re

def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def read(p):return json.loads(p.read_text())

def lot_intervals(seq,k,H,q):
    qty=[0]*k
    lot={}
    C=direct=0
    for t,li in enumerate(seq):
        z=li.split()
        if z[0]=='P':
            c,=map(int,z[1:]);assert 0<=c<k
            direct+=1;continue
        assert z[0]=='M'
        gain=list(map(int,z[1:]))
        assert len(gain)==k and sum(gain)==q and min(gain)>=0
        for c,v in enumerate(gain):
            a=qty[c];b=a+v
            if v:
                for g in range(a//q,(b-1)//q+1):
                    start,_=lot.get((c,g),(t,t))
                    lot[c,g]=(start,t)
                    C+=1
            qty[c]=b
    rem=sum((-x)%q for x in qty)
    diff=[0]*(H+1)
    by=[[0]*(H+1) for _ in range(k)]
    for (c,g),(st,ed) in lot.items():
        last=H-1 if qty[c]<(g+1)*q else ed
        diff[st]+=1;diff[last+1]-=1
        by[c][st]+=1;by[c][last+1]-=1
    def peak(d):
        p=z=0
        for x in d:
            p+=x; z=max(z,p)
        return z
    return dict(V=len(lot)+direct,rem_units=rem,full_lots=sum(x//q for x in qty),
                chunks=C,peak=peak(diff),Dmin=sum(map(peak,by)))

def audit(root):
    frozen=root/'frozen';meas=root/'measured'
    f=frozen/'manifest.json'
    info=read(f)
    ident=digest(f)
    assert (frozen/'manifest.sha256').read_text().split()[0]==ident
    assert digest(frozen/'excluded.txt')==info['exclusions_sha256']
    exclude=set(map(int,(frozen/'excluded.txt').read_text().split()))
    assert len(exclude)==info['exclusions_n']==8289
    src=read(frozen/'exclusion-sources.json')['seed_sources']
    assert sorted(x['rows'] for p,x in src.items() if p.endswith(('solo.csv','seed-ledger.csv')))==[9,30]
    seen={};order=[]
    Nmeta=0
    for batch in info['streams']:
        j=batch['batch']
        p=frozen/f'meta{j}.csv'
        assert digest(p)==batch['metadata_sha256']
        rows=list(csv.DictReader(p.open()))
        assert [int(r['seed']) for r in rows]==list(map(int,(frozen/f'seeds{j}.txt').read_text().split()))
        assert not {int(r['seed']) for r in rows}&exclude
        for y in rows:
            k,t=map(int,(y['K'],y['T']))
            if 6<=k<=20 and t>=14000:
                st=(0 if k<10 else 1 if k<15 else 2,0 if t<24000 else 1)
                layer=''.join(map(str,st));seen[layer]=seen.get(layer,0)+1
                if seen[layer]<=4:order.append((layer,int(y['seed'])))
        Nmeta+=len(rows)
    recs=info['selected_entries']
    assert len(recs)==24 and sorted(order)==sorted((x['layer'],x['seed']) for x in recs)
    keys=set();total=0;rr=[];h24=0;g24=0;g38=0;geo_layers=set()
    for c in recs:
        candidate=frozen/c['input_relative']
        assert digest(candidate)==c['input_sha256']
        case=meas/c['case']
        if not (case/'verified.json').is_file():continue
        v=read(case/'verified.json')
        assert v['case']==c
        p=v['predicted'];f=case/'tape.txt';t=f.read_text().splitlines()
        q,k,H,T,D=map(int,t[0].split())
        assert q==19 and (k,T,D)==(c['K'],c['T'],c['D']) and H==len(t)-1==1000
        assert digest(f)==p['tape_sha256']
        calc=lot_intervals(t[1:],k,H,q)
        assert all(p[a]==b for a,b in calc.items()),(c['case'],calc)
        assert int(re.search(r'brute_checks=([0-9]+)',(case/'tape-build.stderr').read_text())[1])==4
        a={}
        for arm,w in v['replays'].items():
            if w['status']!='official+integer':continue
            key=w.get('verified_same_bytes_as',arm)
            fn=case/'output'/f'{arm}.out'
            assert digest(fn)==w['output_sha256']
            assert len(fn.read_text().splitlines())==39+w['integer']['O']
            oi=case/key/'integer-proc.stdout'
            oj=case/key/'official-proc.stdout'
            assert int(re.fullmatch(r'Score = ([0-9]+)\s*',oj.read_text())[1])==w['score']
            assert read(oi)==w['integer']
            i=w['integer']
            assert i['V']==calc['V'] and i['ending_q_units']==calc['rem_units']
            a[arm]=w['score'];total+=1
        assert len(set(a.values()))<=1
        d='ded-min' in a;pool='pool-minT' in a
        assert not (d and not pool)
        g=pool and p['geom24_headroom_screen']
        h=g and p['one_extra_gram_headroom_gate'];v38=pool and p['geom38_exact_scaled_tape_witness']
        if g:geo_layers.add(c['layer'][0])
        g24+=g;h24+=h;g38+=v38
        keys.add(c['case'])
        rr.append(dict(case=c['case'],layer=c['layer'],K=k,T=T,D=D,**calc,
                       budget_need=p['pool_for_T'],ded=d,pool=pool,
                       score=next(iter(a.values()),None),screen24=g,head24=h,witness38=v38,
                       headroom_interval_numeric=p['support_headroom_interval'],
                       no_capacity_counts={k:x['status'] for k,x in v['replays'].items() if k not in a}))
    old=read(meas/'summary.json');status=read(root/'STATUS.json')
    assert old['completed']==status['completed_cases']==len(rr)
    assert (g24,h24,g38,total)==(old['screen24'],old['headroom24'],old['witness38'],old['arms_official_and_integer'])
    return dict(manifest_sha256=ident,gen_seen_metadata=Nmeta,selected=len(recs),known_seed_exclusions=len(exclude),
                successful_certificates=total,uninspected=24-len(rr),
                Dmin_vs_pool={x:sum((r['ded'],r['pool'])==ab for r in rr) for x,ab in
                              [('both',(True,True)),('pool_only',(False,True)),('ded_only',(True,False)),('neither',(False,False))]},
                stage2=dict(screen24=g24,headroom24=h24,K_bands=len(geo_layers),witness38=g38,
                            next_open=old['next_stage_open']),records=rr)

if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('work',type=Path)
    x=a.parse_args()
    print(json.dumps(audit(x.work),indent=2,ensure_ascii=False))
