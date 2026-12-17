#!/usr/bin/env python3
"""Pre-score exclusion merge for the q16 Morton gate. Reads only sealed older metadata."""
import argparse,csv,hashlib,json,re
from pathlib import Path
BASE='b8f5f5f13eb59cd6138fdd2169a5d5f8ad5048aab9f3619fb629476090fbb706'
ISSUED='1fa9201104385ea1a21a89348f79d426b16798fe73ce4ebe1bcc749d13372c5b'
PREV='5fc68cf3db8172b841f0f4ac4bec2867236ceb7c34cb3439fba89990c98c98ed'
EX=('excluded-seeds.txt','excluded-input-sha256.txt','excluded-canonical-sha256.txt')
def h(b):return hashlib.sha256(b).hexdigest()
def hs(p):return h(p.read_bytes())
def j(p):return json.loads(p.read_bytes())
def csvr(p):return list(csv.DictReader(p.read_text().splitlines()))
def numbers(s):
    a=list(map(int,s.split()));assert all(0<=x<1<<64 for x in a);return a
def hashes(s):
    v=s.split();assert all(re.fullmatch('[0-9a-f]{64}',x) for x in v);return v
def blob(x):return ''.join(f'{x1}\n' for x1 in sorted(x)).encode()
def export(x):return (json.dumps(x,indent=2,ensure_ascii=False)+'\n').encode()

def merge(base,frozen,issued,extras):
    assert hs(base/'inventory.json')==BASE and hs(frozen/'inventory.json')==BASE
    assert hs(frozen/'manifest.json')==PREV and hs(issued)==ISSUED
    a=j(base/'inventory.json');b=j(frozen/'manifest.json')
    assert a['q19_phase1']['included_issued']==1024 and a['base']['old_q16_issued_in_base']==512
    assert b['status']=='frozen' and b['exclusion_sha']==BASE and not b['collision'] and not b['missing']
    assert len(b['rows'])==33 and len(b['issued'] if 'issued' in b else b['streams'])==2
    for n in EX:assert hs(base/n)==hs(frozen/n)==a['sets'][n]['sha256']
    p,q,r=[(base/x).read_text() for x in EX]
    S,H,C=set(numbers(p)),set(hashes(q)),set(hashes(r))
    assert (len(S),len(H),len(C))==(10630,5651,5442)
    rows=csvr(issued);assert len(rows)==2048
    previous={}
    ps=set();ph=set();pc=set()
    for block in b['streams']:
        z=block['block'];s=frozen/f'seeds{z}.txt';m=frozen/f'meta{z}.csv'
        assert hs(s)==block['seeds_sha'] and hs(m)==block['metadata_sha']
        keys=numbers(s.read_text());metadata=csvr(m)
        assert len(keys)==len(metadata)==block['generated' if 'generated' in block else 'n']==1024
        for i,(seed,x) in enumerate(zip(keys,metadata,strict=True)):
            r=rows[1024*z+i]
            assert int(x['seed'])==int(r['seed'])==seed and x['file']==f'{i:04d}'
            assert r['source']==f'gen{z}/{i:04d}.txt' and all(int(r[k])==int(x[k]) for k in ('K','T','D'))
            assert int(r['index'])==1024*z+i  # previous stream had no skipped indices
            u,v=r['input_sha'],r['canonical_sha']
            assert re.fullmatch('[0-9a-f]{64}',u) and re.fullmatch('[0-9a-f]{64}',v)
            assert seed not in S|ps and u not in H|ph and v not in C|pc
            ps.add(seed);ph.add(u);pc.add(v);previous[seed]=(u,v)
    assert len(ps)==len(ph)==len(pc)==2048
    assert all(previous[x['seed']]==(x['input_sha'],x['canonical_sha']) for x in b['rows'])
    S.update(ps);H.update(ph);C.update(pc)
    assert (len(S),len(H),len(C))==(12678,7699,7490)
    extra=[]
    for mode,paths in enumerate(extras):
        for f in paths:
            p=f.read_text();z=numbers(p) if mode==0 else hashes(p)
            (S,H,C)[mode].update(z)
            extra.append(dict(kind=EX[mode],sha256=hs(f),n=len(z),basename=f.name))
    out=dict(zip(EX,(blob(S),blob(H),blob(C)),strict=True))
    inv=dict(version=1,selection_rules_unchanged=True,no_scores_read=True,no_new_gen=True,
             base_exclusion_sha=BASE,old_q16_medium=dict(manifest_sha=PREV,issued_sha=ISSUED,
                 issued_added=2048,prior_selected_referenced=33),
             base_prior_references=dict(q19_issued=1024,q16_fixed_issued=512),
             extras=extra,sets={k:dict(n=len(x.splitlines()),sha256=h(x)) for k,x in out.items()})
    return out,inv

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('base','frozen','issued'):p.add_argument('--'+k,type=Path,required=True)
    for k in ('seeds','raw','canonical'):p.add_argument('--extra-'+k,type=Path,action='append',default=[])
    p.add_argument('--out',type=Path)
    a=p.parse_args()
    out,index=merge(a.base,a.frozen,a.issued,(a.extra_seeds,a.extra_raw,a.extra_canonical))
    v=export(index)
    if a.out:
        a.out.mkdir(exist_ok=False)
        for k,z in dict(out,**{'inventory.json':v}).items():(a.out/k).write_bytes(z)
        (a.out/'SHA256SUMS').write_text(''.join(f'{h(z)}  {k}\n' for k,z in sorted(dict(out,**{'inventory.json':v}).items())))
    print(v.decode(),end='')
if __name__=='__main__':main()
