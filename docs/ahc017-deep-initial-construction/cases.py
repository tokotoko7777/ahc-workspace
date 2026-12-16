from pathlib import Path
import hashlib,json,subprocess,sys,csv
def make(gen,original,excluded,work,tag,n):
    assert n%6==0
    work.mkdir(parents=True,exist_ok=True)
    key=lambda s,i:int.from_bytes(hashlib.sha256(f'AHC017/shared-day-subsets-20261216/{s}/v1/{i}'.encode()).digest()[:8],'little')
    populations={p:[key(p,i) for i in range(360)] for p in ('fixed','dev','devwide','devrepeat','holdout','confirm','stress','stresswide','pilot','stress3','devanchored','aggdev','guarddev','frontierdev','frontiercompare','frontierstress','frontierfixedlive','regretdev','frontierdev2','frontierfactor','scaffolddev','scaffoldfull','scaffoldprefixinit','scaffoldheld','scaffoldstress','counterinit','counterfull','counterfixed')}
    unique={s for a in populations.values() for s in a}
    assert len(unique)==sum(len(a) for a in populations.values())
    assert not unique.intersection(map(int,original.read_text().split()))
    assert not unique.intersection(map(int,excluded.read_text().split()))
    file=work/'manifest.json'
    if file.exists():
        rows=json.loads(file.read_text())
        assert len(rows)==n and all(x['seed']==key(tag,int(x['file'])) for x in rows)
        return rows
    seeds=work/'seeds.txt'
    seeds.write_text(''.join(f'{z}\n' for z in populations[tag]))
    subprocess.run([gen,seeds,'-d',work/'in'],capture_output=True,check=True)
    group=[[] for _ in range(6)]
    for i,s in enumerate(populations[tag]):
        name=f'{i:04d}'
        raw=(work/'in'/(name+'.txt')).read_bytes()
        N,M,D,K=map(int,raw.splitlines()[0].split())
        is_stress='stress' in tag
        if is_stress and K>1.45*((M+D-1)//D):continue
        q=2*(0 if D<=13 else 1 if D<=22 else 2)+(10*M>=26*N if is_stress else 4*K>5*((M+D-1)//D))
        if len(group[q])<n//6:group[q].append(dict(file=name,seed=s,N=N,M=M,D=D,K=K,bucket=q,input_sha=hashlib.sha256(raw).hexdigest()))
    assert [len(val) for val in group]==[n//6]*6,[len(val) for val in group]
    rows=[a for v in group for a in v]
    file.write_text(json.dumps(rows,indent=2)+'\n')
    return rows
if __name__=='__main__':
    gen,original,excluded,work=map(lambda p:Path(p).resolve(),sys.argv[1:5])
    make(gen,original,excluded,work,sys.argv[5],int(sys.argv[6]))
