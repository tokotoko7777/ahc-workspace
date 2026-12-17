#!/usr/bin/env python3
"""Independent audit of already stored three-case pilot output (no solves)."""
import csv,hashlib,json,re,sys
from pathlib import Path
from replay import replay
from replay_bits import replay_bits
d,inp,phys=map(Path,sys.argv[1:])
h=lambda x:hashlib.sha256(x).hexdigest()
a=list(csv.DictReader((d/'scores.csv').open()))
assert len(a)==12 and len({(r['file'],r['arm']) for r in a})==12
by={}
for r in a:
    p=r['file']+'-'+r['arm']
    b=(inp/'in'/(r['file']+'.txt')).read_bytes()
    o,e,j=[(d/(p+'.'+x)).read_bytes() for x in ('out','err','judge')]
    assert (h(b),h(o),h(e),h(j))==tuple(r[k] for k in ('input_sha','out_sha','err_sha','judge_sha'))
    sc=int(re.fullmatch(rb'Score = (\d+)\s*',j)[1])
    x,y=replay(b,o),replay_bits(b,o)
    assert x[:3]==y[:3]==(sc,int(r['pours']),int(r['ops'])) and sc==int(r['cost'])
    if r['chosen']!='0':
        assert o==(phys/f"{r['file']}-q{r['chosen']}-m1.out").read_bytes()
    by.setdefault(r['file'],{})[r['arm']]=r
s=json.loads((d/'summary.json').read_text())
assert len(by)==3 and s['pilot_pass'] and s['valid']==12
rows=[]
for r in by.values():
    assert r['A']['out_sha']==r['B']['out_sha']
    assert r['A']['old_hash']==r['B']['old_hash']
    table=[[r[x][u] for u in ('q19','q38','w19','w38','n19','n38','ops19','ops38')] for x in 'BCD']
    assert table[0]==table[1]==table[2]
    assert all(t['old_score']==r['A']['old_score'] for t in r.values())
    rows.append(dict(file=r['A']['file'],A_B_byte_identical=True,q_arms_match=True,D_selected=int(r['D']['chosen'])))
assert (d/'off-k4-A.out').read_bytes()==(d/'off-k4-D.out').read_bytes()
print(json.dumps(dict(readback=rows,raw_files_SHA_checked=36,old_K4_fixed_same=True,official_independent_same=12),indent=2))
