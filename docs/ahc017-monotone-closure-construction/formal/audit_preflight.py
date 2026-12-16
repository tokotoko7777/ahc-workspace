#!/usr/bin/env python3
from pathlib import Path
import csv,io,collections,json,hashlib,zipfile,sys
B="d0df8fa1417278e9651668acc68d3e015497d1da6b5f2ebe599be27be07efa5d"
O="a143383aef48481af19fe83d8bb2397feb641ca17bc6d5cb685ce085938c8ab7"
S="0522b6c3da4e413908209488368988ebce3b3809c0d9278dc9adaf804896fa23"
M="c0b61e8778c144354d0dbfcd871d87dc856651ddeb1b3fad5686de9c5ac061fa"
R="b9d509d0abb853b26d99a2a568b8240e4571f8fabf5e0f0e698a74887a18edf9"
F="2bca4e5a454c7333ef61b4fe1ccf8a95c4c0725f48e67aa0b7e3595aa16fc8f3"
N=2000;K=10**9; WIN='bowwowforeach';TOP=1993227663417
def sha(blob):return hashlib.sha256(blob).hexdigest()
def calc(row,basis):return sum((2*K*m+x)//(2*x) for m,x in zip(basis,row,strict=True) if x>0)
def calc_check(row,basis):
    val=0
    for x,m in zip(row,basis,strict=True):
        if x<1:continue
        q,r=divmod(m*K,x)
        val+=q+(2*r>=x)
    return val
def archive(d):
    files=('Cargo.lock','src/bin/gen.rs','src/lib.rs')
    if (d/'archive.zip').is_file():
        raw=(d/'archive.zip').read_bytes();assert sha(raw)==B
        z=zipfile.ZipFile(io.BytesIO(raw))
        remote_seed=json.loads(z.read('ahc017//data.json'))['seeds']['private']
        remote_tools={p:z.read('ahc017//tools/'+p) for p in files}
        scores=z.read('ahc017//standings_scores.csv')
        matrix=z.read('ahc017//relative_results.csv')
        tooling=(d/'tools.zip').read_bytes()
        official=(d/'seeds').read_bytes()
        result=(d/'ranks').read_bytes()
    else:
        z=zipfile.ZipFile(d/'verified-score-evidence.zip')
        meta=json.loads(z.read('identity.json'))
        assert meta['complete_public_archive_sha256']==B
        tooling=z.read('tools.zip');official=z.read('seeds');result=z.read('ranks')
        scores=z.read('standing-scores.csv');matrix=z.read('case-costs.csv')
        remote_seed=json.loads(z.read('provider-seeds.json'))
        remote_tools={p:z.read('provider-tools/'+p) for p in files}
    assert sha(tooling)==O and sha(official)==S and sha(result)==F and sha(scores)==R and sha(matrix)==M
    t=zipfile.ZipFile(io.BytesIO(tooling))
    seeds=list(map(int,official.decode().splitlines()))
    assert len(seeds)==len(set(seeds))==N and remote_seed==seeds
    assert all(t.read('tools/'+p)==remote_tools[p] for p in files)
    rank=json.loads(result)
    assert [r['UserScreenName'] for r in rank if r['Place']==1]==[WIN]
    tm=csv.reader(io.StringIO(matrix.decode()))
    assert next(tm)==[f'private_{i}' for i in range(N)]
    rows=[tuple(map(int,r)) for r in tm]
    assert len(rows)==994 and all(len(r)==N for r in rows)
    basis=[min(x for x in v if x>0) for v in zip(*rows,strict=True)]
    grouped=collections.defaultdict(set)
    for r in rows:grouped[calc(r,basis)].add(r)
    sr=csv.reader(io.StringIO(scores.decode()));assert next(sr)==['rank','score']
    official_scores=[(int(a),int(b)) for a,b in sr]
    assert len(official_scores)==804 and max(grouped)==TOP and max(score for _,score in official_scores)==TOP
    assert all(len(grouped[x])==1 for _,x in official_scores)
    place_counts=collections.Counter(u["Place"] for u in rank)
    assert set(place_counts)=={p for p,_ in official_scores}
    totals=collections.Counter(calc(r,basis) for r in rows)
    assert {x:v for x,v in totals.items() if x>0}=={x:place_counts[p] for p,x in official_scores if x>0}
    assert all(all(x<=0 for x in r) for r in grouped[0])
    prior=0
    for p,x in official_scores:
        assert p==prior+1
        prior+=place_counts[p]
    selected=[next(iter(grouped[x])) for p,x in official_scores for _ in range(place_counts[p])]
    assert len(selected)==len(rank)==2706
    assert basis==[min(x for x in v if x>0) for v in zip(*selected,strict=True)]
    winner=next(iter(grouped[TOP]));assert calc_check(winner,basis)==TOP
    return seeds,basis,selected,winner,dict(cases=N,public_rows=len(rows),distinct_rank_rows=len(official_scores),ranked_users=len(selected),nonzero_users=sum(totals[s] for s in totals if s>0),winner=[WIN,TOP],
      score_matrix_sha256=M,score_ranks_sha256=R,archive_sha256=B,official_tool_sha256=O,official_seeds_sha256=S,
      public_tool_sources_equal={p:t.read('tools/'+p)==remote_tools[p] for p in files})
def inputs(path,seeds):
    digest=hashlib.sha256();out=[]
    for i,seed in enumerate(seeds):
        name=f'{i:04d}';raw=(path/(name+'.txt')).read_bytes();digest.update(raw)
        n,m,d,k=map(int,raw.splitlines()[0].split())
        assert len(raw.splitlines())==1+n+m
        out.append(dict(file=name,seed=seed,N=n,M=m,D=d,K=k,input_sha256=sha(raw)))
    return digest.hexdigest(),out
if __name__=='__main__':
    d=Path(sys.argv[1]);g=Path(sys.argv[2]);o=Path(sys.argv[3]);o.mkdir(parents=True,exist_ok=True)
    names,base,all_,winner,meta=archive(d)
    digest,manifest=inputs(g,names);meta['ordered_inputs_sha256']=digest
    for r,b,w in zip(manifest,base,winner,strict=True):r.update(official_min=b,winner_cost=w)
    with (o/'manifest.csv').open('w') as f:
        w=csv.DictWriter(f,fieldnames=list(manifest[0]),lineterminator='\n');w.writeheader();w.writerows(manifest)
    (o/'identity.json').write_text(json.dumps(meta,indent=2)+'\n')
    print(json.dumps(meta,indent=2))
