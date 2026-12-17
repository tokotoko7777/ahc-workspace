#!/usr/bin/env python3
"""Before any analysis, independently verify Morton freeze and save all issued metadata."""
import argparse,csv,hashlib,io,json
from pathlib import Path
ORIGIN=0xa04816b19f5ec337
LABELS=tuple(f'K{k}-T{t}-D{d}' for k in range(3) for t in range(3) for d in range(3))
OFF=('off-short','off-between','off-at-24k','off-long','off-mid-K','off-K6')
PERM=('ABD','BDA','DAB','ADB','DBA','BAD')
EX=('excluded-seeds.txt','excluded-input-sha256.txt','excluded-canonical-sha256.txt')
KEYS=('input_sha','canonical_sha','seed','index','K','T','D','source')
def h(x):return hashlib.sha256(x).hexdigest()
def sha(p):return h(p.read_bytes())
def j(p):return json.loads(p.read_bytes())
def label(k,t,d):
    if 15<=k<=20 and 14000<=t<24000:
        return f'K{int(k>=17)+int(k>=19)}-T{int(t>=16000)+int(t>=20000)}-D{int(d>=100)+int(d>=1000)}'
    if k>=15 and t<=6000:return OFF[0]
    if k>=15 and t<14000:return OFF[1]
    if k>=15 and 24000<=t<28000:return OFF[2]
    if k>=15 and t>=30000:return OFF[3]
    if 7<=k<=14 and t>=14000:return OFF[4]
    if k==6 and t>=16006:return OFF[5]
    return None
def sm(i):
    mask=(1<<64)-1
    z=(ORIGIN+(i+1)*0x9e3779b97f4a7c15)&mask
    for amount,mul in [(30,0xbf58476d1ce4e5b9),(27,0x94d049bb133111eb)]:
        z=((z^(z>>amount))*mul)&mask
    return z^(z>>31)
def proof(a):
    f=a.run/'frozen'
    assert not (a.run/'scored').exists(),'pre-score readback must precede scoring'
    m=f/'manifest.json';msha=sha(m)
    assert msha==a.manifest_sha and (f/'manifest.sha256').read_text()==f'{msha}  manifest.json\n'
    r=j(m)
    assert r['runner_sha']==sha(a.runner) and r['register_sha']==sha(a.register)
    assert r['exclusion_sha']==sha(f/'inventory.json')
    e=j(f/'inventory.json')
    assert e['old_q16_medium']['issued_added']==2048
    for p in EX:assert sha(f/p)==e['sets'][p]['sha256']
    S=set(map(int,(f/EX[0]).read_text().split()))
    H=set((f/EX[1]).read_text().split());C=set((f/EX[2]).read_text().split())
    assert len(S)>=12678 and len(H)>=7699 and len(C)>=7490
    assert r['seed_origin']==hex(ORIGIN) and r['block_size']==1024 and r['max_block']==3
    assert r['status']=='frozen' and not r['collision'] and not r['missing']
    picked={};seen=set();records=[];prev_hashes=0;prev_canonical=0;within_hash=0;within_canonical=0
    hv=set();cv=set()
    for b,y in enumerate(r['streams']):
        assert len(picked)<33
        wants=[(i,sm(i)) for i in range(1024*b,1024*(b+1)) if sm(i) not in S]
        sp=f/f'seeds{b}.txt';mp=f/f'meta{b}.csv'
        assert y['block']==b and sha(sp)==y['seeds_sha'] and sha(mp)==y['metadata_sha']
        assert tuple(s for i,s in wants)==tuple(map(int,sp.read_text().split()))
        rows=list(csv.DictReader(mp.read_text().splitlines()))
        assert len(wants)==len(rows)==y['n']
        for j0,((i,s),x) in enumerate(zip(wants,rows,strict=True)):
            assert x['file']==f'{j0:04d}' and int(x['seed'])==s and s not in seen
            seen.add(s)
            k,t,d=(int(x[z]) for z in ('K','T','D'));fn=f'gen{b}/{j0:04d}.txt'
            raw=(f/fn).read_bytes();h0=h(raw);c=h(b' '.join(raw.split()))
            assert tuple(map(int,raw.splitlines()[0].split()))==(20,k,1000,t,d)
            prev_hashes+=h0 in H;prev_canonical+=c in C
            within_hash+=h0 in hv;within_canonical+=c in cv;hv.add(h0);cv.add(c)
            y0=(h0,c,s,i,k,t,d,fn);records.append(y0)
            q=label(k,t,d)
            if q is not None:picked.setdefault(q,y0)
    assert 1<=len(r['streams'])<=3 and len(r['rows'])==len(picked)==33
    assert [x['id'] for x in r['rows']]==list(LABELS+OFF)
    old=set();norm=set()
    for i,row in enumerate(r['rows']):
        v=tuple(row[k] for k in KEYS)
        assert v==picked[row['id']] and row['order']==PERM[i%6]
        assert v[0] not in H|old and v[1] not in C|norm
        old.add(v[0]);norm.add(v[1])
        assert (f/row['file']).read_bytes()==(f/row['source']).read_bytes()
    b=io.StringIO(newline='');w=csv.writer(b);w.writerow(KEYS);w.writerows(records);payload=b.getvalue().encode()
    if a.issued_out:
        with a.issued_out.open('xb') as z:z.write(payload)
    return dict(issued=len(records),issued_sha=h(payload),cohort=33,main=27,off=6,
                blocks=len(r['streams']),manifest_sha=msha,no_scores_read=True,
                collision_counts_all_not_used_to_replace_cases=dict(prior_raw=prev_hashes,prior_canon=prev_canonical,
                    repeated_raw=within_hash,repeated_canon=within_canonical))
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('run',type=Path)
    p.add_argument('--manifest-sha',required=True)
    p.add_argument('--runner',type=Path,required=True);p.add_argument('--register',type=Path,required=True)
    p.add_argument('--issued-out',type=Path)
    a=p.parse_args()
    print(json.dumps(proof(a),ensure_ascii=False,indent=2))
if __name__=='__main__':main()
