#!/usr/bin/env python3
"""Frozen AHC072 test, exact scores on all historical inputs, and all-rank recomputation."""
import argparse
import csv
import hashlib
import io
import json
import multiprocessing as mp
import os
from pathlib import Path
import subprocess
import tempfile
from verify import run_case,FIELDS

N=2000
TOP=('mech_39',1_995_670_086_683)
HASH={
 'seeds':'67cf8463e118af25951c5e583a5b41607e58143174ac6aa6ca8477285fa70323',
 'inputs':'ddba4faf734b71fe1b58bc35696fdeb51af863ff7bf0938406f972d63bc25770',
 'scores':'a67a32d6e01197c53bee4b616c21c77f978c03005b1071ec03bf10bff1705a6d'
}

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def total(a,b):
    # Scores are nonnegative; exact round-half-up, done separately per case.
    return sum((2_000_000_000*m+s)//(2*s) for s,m in zip(a,b,strict=True) if s>0)

def worker(item):
    a,cpu,rows=item
    os.sched_setaffinity(0,{cpu})
    output=a.work/'checkpoint'/f'{cpu}.csv'
    cached=list(csv.DictReader(output.open())) if output.is_file() else []
    done={(r['file'],r['arm']) for r in cached}
    with output.open('a',newline='') as f,tempfile.TemporaryDirectory(dir=a.work) as cwd:
        w=csv.DictWriter(f,fieldnames=FIELDS,lineterminator='\n')
        if not cached:w.writeheader()
        for i,row in enumerate(rows):
            ip=a.work/'in'/(row['file']+'.txt')
            arms=list(zip(('candidate','random','legacy'),(a.candidate,a.random,a.legacy),strict=True))
            if i%2:arms.reverse()
            for name,bin in arms:
                if (row['file'],name) in done:continue
                z=run_case(ip,row['seed'],name,bin,a.vis,cwd)
                assert z['slimes']==int(row['M'])
                w.writerow(z);f.flush()
            if i%36==35:print(f'CPU{cpu} {i+1}/{len(rows)}',flush=True)
    return list(csv.DictReader(output.open()))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('seeds','inputs','scores','ranks','gen','vis','candidate','random','legacy','source','work'):
        p.add_argument(k,type=lambda x:Path(x).resolve())
    p.add_argument('--freeze',required=True)
    p.add_argument('--cpus',default='0,1,2,3,4,5,6,7')
    a=p.parse_args()
    assert sha(a.source)==a.freeze
    assert all(sha(getattr(a,name))==expected for name,expected in HASH.items())
    ranked=json.loads(a.ranks.read_text())
    assert [v['UserScreenName'] for v in ranked if v['Place']==1]==[TOP[0]]
    rows=list(csv.DictReader(a.inputs.open()))
    assert [r['file'] for r in rows]==[f'{i:04}' for i in range(N)]
    seed_lines=a.seeds.read_text().splitlines()
    assert [r['seed'] for r in rows]==seed_lines and len(set(seed_lines))==N
    a.work.mkdir(parents=True,exist_ok=True)
    (a.work/'checkpoint').mkdir(exist_ok=True)
    manifest={'source':a.freeze,'archives':HASH,'cpus':a.cpus}
    manifest.update({f'{k}_sha':sha(getattr(a,k)) for k in ('candidate','random','legacy','gen','vis','ranks')})
    meta=a.work/'manifest.json'
    if meta.is_file():assert json.loads(meta.read_text())==manifest
    else:meta.write_text(json.dumps(manifest,indent=2)+'\n')
    gp=subprocess.run([a.gen,a.seeds,'--dir',a.work/'in','--verbose'],capture_output=True,check=True)
    generated=list(csv.DictReader(io.StringIO(gp.stdout.decode())))
    assert generated==rows
    digest=hashlib.sha256()
    for v in rows:
        test=a.work/'in'/(v['file']+'.txt')
        data=test.read_bytes();digest.update(data)
        line,*ss=data.decode().splitlines()
        assert line.split()==[v['N'],v['K']]
        assert len(ss)==int(v['N']) and sum(r.count('#') for r in ss)==int(v['walls'])
        assert sum(c.islower() for r in ss for c in r)==int(v['M'])
    with a.scores.open(newline='') as score:
        rd=csv.reader(score);assert next(rd)==['min','1000000000','https://img.atcoder.jp/ahc072/BrsBAXF2.html']
        table={name:list(map(int,seq)) for name,*seq in rd}
    assert len(table)==1056 and all(len(x)==N for x in table.values())
    refs=[min(x for x in col if x>0) for col in zip(*table.values(),strict=True)]
    archive_rank={k:total(v,refs) for k,v in table.items()}
    assert max(archive_rank,key=archive_rank.get)==TOP[0] and archive_rank[TOP[0]]==TOP[1]
    print('Verified official generator order/metadata; official original rank 1:',TOP,flush=True)
    ids=[int(x) for x in a.cpus.split(',')]
    assert len(ids)==len(set(ids)) and set(ids)<=os.sched_getaffinity(0)
    with mp.Pool(len(ids)) as pool:
        all_runs=[x for part in pool.map(worker,[(a,cpu,rows[i::len(ids)]) for i,cpu in enumerate(ids)]) for x in part]
    case={}
    for k in ('legacy','random','candidate'):
        q=sorted((x for x in all_runs if x['arm']==k),key=lambda x:x['file'])
        assert [(x['file'],x['seed']) for x in q]==[(r['file'],r['seed']) for r in rows]
        assert all(float(x['seconds'])<2 for x in q)
        case[k]=q
    raw={k:[int(x['score']) for x in vals] for k,vals in case.items()}
    for j in range(N):assert len(set(case[k][j]['sha_in'] for k in case))==1
    can=raw['candidate'];rnd=raw['random'];old=raw['legacy']
    updated=[min(x,y) for x,y in zip(refs,can,strict=True)]
    common=[min(z,b,c) for z,b,c in zip(updated,rnd,old,strict=True)]
    ref_rank={k:total(v,updated) for k,v in table.items()}
    common_rank={k:total(v,common) for k,v in table.items()}
    own=total(can,updated)
    with (a.work/'cases.csv').open('w',newline='') as f:
        columns=('file','seed','N','K','slimes','walls','input_sha','legacy_raw','random_raw','candidate_raw',
                 'winner_raw','archive_min','candidate_min','common_min',
                 'legacy_seconds','random_seconds','candidate_seconds','candidate_sha','candidate_metrics')
        w=csv.writer(f,lineterminator='\n');w.writerow(columns)
        for i,r in enumerate(rows):
            c=case['candidate'][i]
            w.writerow([r['file'],r['seed'],r['N'],r['K'],r['M'],r['walls'],c['sha_in'],old[i],rnd[i],can[i],
                table[TOP[0]][i],refs[i],updated[i],common[i],
                case['legacy'][i]['seconds'],case['random'][i]['seconds'],c['seconds'],c['sha_out'],c['metrics']])
    def wtl(a,b):return [sum(x<y for x,y in zip(a,b,strict=True)),sum(x==y for x,y in zip(a,b,strict=True)),sum(x>y for x,y in zip(a,b,strict=True))]
    out=dict(manifest,cases=N,participants=len(table),ordered_input_sha=digest.hexdigest(),
             archives_absolute_winner=sum(table[TOP[0]]),
             archived_winner=TOP[0],archived_winner_relative=TOP[1],
             winner_under_candidate_ref=ref_rank[TOP[0]],
             highest_historical_under_candidate_ref=max(ref_rank,key=ref_rank.get),
             highest_historical_relative_under_candidate_ref=max(ref_rank.values()),
             all_comparison_refs_changed=sum(x!=y for x,y in zip(refs,common,strict=True)),
             winner_under_common_ref=common_rank[TOP[0]],candidate_changed_refs=sum(a!=b for a,b in zip(refs,updated,strict=True)),
             raw={k:sum(v) for k,v in raw.items()},
             archived_basis={k:total(v,refs) for k,v in raw.items()},
             same_common_basis={k:total(v,common) for k,v in raw.items()},
             candidate_recomputed=own,hypothetical_rank=1+sum(v>own for v in ref_rank.values()),
             hypothetical_ties=sum(v==own for v in ref_rank.values()),candidate_wtl_vs_random=wtl(can,rnd),
             candidate_wtl_vs_legacy=wtl(can,old),
             wall_max={k:max(float(x['seconds']) for x in z) for k,z in case.items()})
    (a.work/'summary.json').write_text(json.dumps(out,indent=2)+'\n')
    print(json.dumps(out,indent=2),flush=True)
if __name__=='__main__':main()

