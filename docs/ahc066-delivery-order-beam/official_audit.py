#!/usr/bin/env python3
"""Recreate the frozen AHC066 contest, then recalculate every rank."""
import argparse,csv,hashlib,json,multiprocessing as mp,os,subprocess as sp,tempfile
from pathlib import Path
from verify import FIELDS,run_case
FIXED={
 'seeds':'d88ec61a00aa2dfb0be89801a7320e56550cf9c71cc2e6959f79c5eb057cf9ae',
 'inputs':'50bfe8fa4be3e043f924c9bb6797fa78db9d0fc28c4db3f5a270934d77ecf7d1',
 'scores':'edde18d960f3f47b2fad0ffa8e539274ce2d18797b73dca7d30c49d179866a82'
}
CASES=2000
def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for buf in iter(lambda:f.read(1<<20),b''):h.update(buf)
    return h.hexdigest()
def roster(src):
    with src.open(newline='') as f:
        rd=csv.reader(f)
        assert next(rd)==['min','1000000000','https://img.atcoder.jp/ahc063/O25rQjiK.html']
        for user,*xs in rd:
            assert len(xs)==CASES
            v=list(map(int,xs))
            assert all(vv!=0 for vv in v)
            yield user,v
def total(vals,mins):
    return sum((2_000_000_000*b+a)//(2*a) for a,b in zip(vals,mins,strict=True) if a>0)
def worker(args):
    cpu,rows,a=args
    os.sched_setaffinity(0,{cpu})
    out=[]
    with tempfile.TemporaryDirectory(dir=a.work) as d:
        for i,row in enumerate(rows):
            case=a.work/'in'/(row['file']+'.txt')
            for arm in (a.baseline,a.binary):
                out.append(run_case(case,row['seed'],arm,a.vis,None,d))
            if i%48==47:print(f'CPU{cpu}: {i+1}/{len(rows)} cases scored',flush=True)
    return out
def main():
    q=argparse.ArgumentParser(description=__doc__)
    for k in ('seeds','inputs','scores','ranks','gen','traced','vis','binary','baseline','source','work'):
        q.add_argument(k,type=Path)
    q.add_argument('--freeze',required=True)
    q.add_argument('--cpus',default='0,1,2,3,4,5,6')
    q.add_argument('--reuse-run',action='store_true')
    a=q.parse_args()
    for k,v in vars(a).items():
       if isinstance(v,Path):setattr(a,k,v.resolve())
    assert sha(a.source)==a.freeze
    for n,h in FIXED.items():assert sha(getattr(a,n))==h
    official_rank=json.loads(a.ranks.read_text())
    assert [v['UserScreenName'] for v in official_rank if v['Place']==1]==['kurakura']
    rows=list(csv.DictReader(a.inputs.open()))
    assert len(rows)==CASES and [r['file'] for r in rows]==[f'{i:04}' for i in range(CASES)]
    assert [r['seed'] for r in rows]==a.seeds.read_text().splitlines()
    assert len({r['seed'] for r in rows})==CASES
    a.work.mkdir(parents=True,exist_ok=True)
    a_result=a.work/'audited.csv'
    if not a.reuse_run:
        sp.run([a.gen,a.seeds],cwd=a.work,check=True)
        traced=sp.run([a.traced,a.seeds,'--dir','traced'],cwd=a.work,check=True,capture_output=True)
        assert traced.stderr.decode().splitlines()==[f"AHC066_W,{r['seed']},{r['W']}" for r in rows]
    batch=hashlib.sha256()
    for r in rows:
        case=a.work/'in'/(r['file']+'.txt')
        p=case.read_bytes();assert p==(a.work/'traced'/case.name).read_bytes()
        assert p.decode().splitlines()[0].split()==[r[k] for k in ('N','M','T')]
        batch.update(p)
    print('Identity verified:',CASES,batch.hexdigest(),flush=True)
    original=dict(roster(a.scores));assert len(original)==1268
    minima=[min(x for x in col if x>0) for col in zip(*original.values(),strict=True)]
    archive={user:total(v,minima) for user,v in original.items()}
    assert max((v,k) for k,v in archive.items())==(1_893_330_847_366,'kurakura')
    if a.reuse_run:
      checked=list(csv.DictReader(a_result.open()))
    else:
      cpus=[int(x) for x in a.cpus.split(',')];assert not set(cpus)-os.sched_getaffinity(0)
      with mp.Pool(len(cpus)) as pool:
        checked=[r for batch_rows in pool.map(worker,[(cpu,rows[k::len(cpus)],a) for k,cpu in enumerate(cpus)]) for r in batch_rows]
      checked.sort(key=lambda r:(r['file'],r['arm']))
      with a_result.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=FIELDS);w.writeheader();w.writerows(checked)
    across={}
    for arm in (a.baseline,a.binary):
        cells=[r for r in checked if r['arm']==arm.name]
        assert len(cells)==CASES and [r['file'] for r in cells]==[x['file'] for x in rows]
        assert all(int(r['score'])>0 and int(r['complete'])==int(r['balls']) and float(r['elapsed_ms'])<2000 for r in cells)
        across[arm.name]=cells
    old,new=([int(r['score']) for r in across[k.name]] for k in (a.baseline,a.binary))
    joined=[min(x,y) for x,y in zip(minima,new,strict=True)]
    table={user:total(v,joined) for user,v in original.items()}
    own=total(new,joined)
    with (a.work/'case_comparison.csv').open('w',newline='') as f:
       w=csv.writer(f);w.writerow('file seed input_sha old_raw new_raw old_ref new_ref historical_winner_raw'.split())
       for i,r in enumerate(rows):
          w.writerow([r['file'],r['seed'],across[a.binary.name][i]['sha256'],old[i],new[i],minima[i],joined[i],original['kurakura'][i]])
    result=dict(
        cases=CASES,participants=len(original),ordered_input_sha256=batch.hexdigest(),
        archive_hashes=FIXED,source_sha256=a.freeze,binary_sha256=sha(a.binary),
        baseline_binary_sha256=sha(a.baseline),winning_user='kurakura',
        archived_winner=archive['kurakura'],winner_under_recomputed=table['kurakura'],
        best_existing_user=max(table,key=table.get),best_existing_score=max(table.values()),
        old_absolute=sum(old),new_absolute=sum(new),old_historical_relative=total(old,minima),
        new_historical_relative=total(new,minima),old_under_new_minima=total(old,joined),
        new_recomputed_relative=own,new_rank=1+sum(v>own for v in table.values()),
        exact_ties=sum(v==own for v in table.values()),minima_changed=sum(x!=y for x,y in zip(minima,joined,strict=True)),
        absolute_wtl=[sum(x>y for x,y in zip(old,new)),sum(x==y for x,y in zip(old,new)),sum(x<y for x,y in zip(old,new))],
        candidate_max_elapsed_ms=max(float(z['elapsed_ms']) for z in across[a.binary.name]),
        candidate_switched=sum(int(z['switched']) for z in across[a.binary.name]),
        candidate_nested=sum(bool(int(z['nested'])) for z in across[a.binary.name]),
    )
    (a.work/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2),flush=True)
if __name__=='__main__':main()
