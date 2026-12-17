#!/usr/bin/env python3
"""Reproducible metadata-only selection. Does NOT run gen or score specimens."""
import argparse
import csv
import hashlib
import json
from pathlib import Path

MASK=(1<<64)-1
ORIGIN=0xa0482012c0170001
GAMMA=0x9e3779b97f4a7c15
K_BANDS=((6,9),(10,14),(15,20))
T_BANDS=((14000,23999),(24000,64000))
TAKE=4

def seed_at(i):
    z=(ORIGIN+GAMMA*(i+1))&MASK
    z=((z^(z>>30))*0xbf58476d1ce4e5b9)&MASK
    z=((z^(z>>27))*0x94d049bb133111eb)&MASK
    return z^(z>>31)

def exclusion(p):
    b=p.read_bytes()
    xs=[int(s) for s in b.split()]
    assert all(0<=x<=MASK for x in xs)
    return set(xs),hashlib.sha256(b).hexdigest()

def candidates(lo,hi,excluded):
    # All functions are pure; fixed stream indices never change.
    assert (lo,hi) in ((0,256),(256,512))
    return [(i,seed_at(i)) for i in range(lo,hi) if seed_at(i) not in excluded]

def id_of(K,T):
    for i,(a,b) in enumerate(K_BANDS):
        if a<=K<=b:
            for j,(c,d) in enumerate(T_BANDS):
                if c<=T<=d:return f'{i}{j}'
    return None

def select(excluded,streams):
    assert len(streams) in (1,2)
    groups={f'{i}{j}':[] for i in range(3) for j in range(2)}
    reports=[]
    for batch,path in enumerate(streams):
        if batch:
            assert any(len(l)<TAKE for l in groups.values()),'extension only on metadata shortage'
        ids=candidates(256*batch,256*(batch+1),excluded)
        b=path.read_bytes()
        rows=list(csv.DictReader(b.decode().splitlines()))
        assert len(rows)==len(ids) and set(rows[0])=={'file','seed','K','T','D'}
        for f,(i,s) in enumerate(ids):
            r=rows[f]
            assert int(r['seed'])==s and r['file']==f'{f:04d}'
            k,t,d=map(int,(r['K'],r['T'],r['D']))
            assert 4<=k<=20 and 4000<=t<=64000 and 10<=d<=10000
            slot=id_of(k,t)
            if slot is not None and len(groups[slot])<TAKE:
                groups[slot].append(dict(batch=batch,file_index=f,stream_index=i,seed=s,K=k,T=t,D=d))
        reports.append(dict(batch=batch,length=len(ids),metadata_sha256=hashlib.sha256(b).hexdigest()))
    return dict(rule='AHC048: fixed-q19 support≤3, unseen24 metadata only',origin=ORIGIN,
                gamma=GAMMA,streams=reports,K_bands=K_BANDS,T_bands=T_BANDS,quota=TAKE,
                need_extension=len(streams)==1 and any(len(l)<TAKE for l in groups.values()),
                complete=all(len(l)==TAKE for l in groups.values()),selected=groups)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exclude',type=Path,required=True)
    g=p.add_mutually_exclusive_group(required=True)
    g.add_argument('--seed-batch',type=int,choices=(0,1))
    g.add_argument('--freeze-meta',type=Path,nargs='+')
    x=p.parse_args()
    closed,sha=exclusion(x.exclude)
    if x.seed_batch is not None:
        b=x.seed_batch
        for i,z in candidates(256*b,256*(b+1),closed):print(z)
    else:
        d=select(closed,x.freeze_meta)
        d['excluded_count']=len(closed);d['exclusion_sha256']=sha
        print(json.dumps(d,indent=2,ensure_ascii=False))

if __name__=='__main__':main()
