#!/usr/bin/env python3
"""AHC058: exact independent replay and official Rust visualizer in a serial A/B."""
from argparse import ArgumentParser
from collections import Counter
from pathlib import Path
import csv
import hashlib
import math
import re
import subprocess
import tempfile
import time

def simulation(data, answer):
    a=list(map(int,data.split()))
    n,l,turns,wallet=a[:4]
    assert (n,l,turns,wallet)==(10,4,500,1) and len(a)==54
    yield_rates=a[4:14]
    prices=[a[14+j:n+14+j] for j in range(0,n*l,n)]
    state=[[1,1,1,1] for _ in range(n)]
    upgrades=[[0,0,0,0] for _ in range(n)]
    acts=[]
    count=Counter()
    spent=0
    active=[]
    first3=turns
    first2=turns
    for line in answer.splitlines():
        line=line.strip()
        if not line or line.startswith(b'#'):
            continue
        v=list(map(int,line.split()))
        assert v==[-1] or (len(v)==2 and 0<=v[0]<l and 0<=v[1]<n)
        acts.append(v)
    assert len(acts)==turns
    wealth=[wallet]
    for t,act in enumerate(acts):
        if act!=[-1]:
            tier,i=act
            count[(tier,i)]+=1
            upgrades[i][tier]+=1
            required=upgrades[i][tier]*prices[tier][i]
            assert wallet>=required,(t,wallet,required)
            wallet-=required
            spent+=required
            active.append(t)
            if tier==2: first2=min(first2,t)
            if tier==3: first3=min(first3,t)
        # Each lane is a separate chain. Use the beginning-of-turn counts
        # together, not newly arrived machines of this turn.
        nxt=[[
            stock[0]+stock[1]*p[1],
            stock[1]+stock[2]*p[2],
            stock[2]+stock[3]*p[3],
            stock[3],
        ] for stock,p in zip(state,upgrades)]
        wallet+=sum(rate*stock[0]*p[0] for rate,stock,p in zip(yield_rates,state,upgrades))
        state=nxt
        wealth.append(wallet)
    assert wallet>0
    score=math.floor(100000.0*math.log2(wallet)+0.5)
    return int(score),wallet,len(active),first2,first3,spent

def digest_int(tag,i):
    return int.from_bytes(hashlib.sha256(f'ahc058/timed-lane-v2/{tag}/{i}'.encode()).digest()[:8],'little')

def main():
    p=ArgumentParser(description=__doc__)
    p.add_argument('--gen',type=Path,required=True)
    p.add_argument('--vis',type=Path,required=True)
    p.add_argument('--official-tools',type=Path)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--split',choices=['dev','holdout','bare','released','smoke'],required=True)
    p.add_argument('--count',type=int,required=True)
    p.add_argument('--arm',action='append',required=True)
    a=p.parse_args()
    arms=[(x.split('=',1)[0],Path(x.split('=',1)[1]).resolve()) for x in a.arm]
    gen,vis=a.gen.resolve(),a.vis.resolve()
    metrics='initial warm clean init_ms prefix continued blocks trials changed legal accepted macro macro_legal macro_accepted macro_best focus start slots removed transferred transfer_tests after_transfer off_pre off_final elapsed_ms warm_hash'.split()
    with tempfile.TemporaryDirectory() as td,a.out.open('w',newline='') as rows:
        work=Path(td)
        if a.split!='released':
            seeds=[digest_int(a.split,i) for i in range(a.count)]
            seedfile=work/'seeds.txt'
            seedfile.write_text(''.join(f'{x}\n' for x in seeds))
            subprocess.run([gen,seedfile],cwd=work,check=True,capture_output=True)
            src=work/'in'
        else:
            src=a.official_tools.resolve()/'in'
            seeds=list(map(int,(a.official_tools/'seeds.txt').read_text().split()))[:a.count]
            assert len(seeds)==a.count
        fields=['split','case','seed','sha256','arm','score','apples','seconds','upgrades','first2','first3','spent','answer_sha256']+metrics
        writer=csv.DictWriter(rows,fieldnames=fields,lineterminator='\n')
        writer.writeheader()
        seen={}
        answer=work/'answer.txt'
        for i,seed in enumerate(seeds):
            path=src/f'{i:04d}.txt'
            data=path.read_bytes()
            sha=hashlib.sha256(data).hexdigest()
            assert sha not in seen, (seen[sha],seed) if sha in seen else ''
            seen[sha]=seed
            offset=i%len(arms)
            order=arms[offset:]+arms[:offset]
            if i&1:order=order[::-1]
            for label,binary in order:
                start=time.perf_counter()
                r=subprocess.run([binary],input=data,capture_output=True,check=True,timeout=2.5)
                elapsed=time.perf_counter()-start
                assert elapsed<2.0,(a.split,i,label,elapsed)
                score,apples,upgrades,first2,first3,spent=simulation(data,r.stdout)
                answer.write_bytes(r.stdout)
                j=subprocess.run([vis,path,answer],cwd=work,capture_output=True,text=True,check=True,timeout=10.0)
                assert re.fullmatch(r'Score = [0-9]+\s*',j.stdout) and int(j.stdout.split()[-1])==score,(i,label,score,j.stdout,j.stderr)
                info=dict(re.findall(r'(\w+)=([0-9.]+)',r.stderr.decode()))
                if 'score' in info:
                    assert int(info['score'])==score and int(info['apples'])==apples
                info={k:v for k,v in info.items() if k in metrics}
                writer.writerow(dict(split=a.split,case=i,seed=seed,sha256=sha,arm=label,
                    score=score,apples=apples,seconds=f'{elapsed:.6f}',upgrades=upgrades,
                    first2=first2,first3=first3,spent=spent,answer_sha256=hashlib.sha256(r.stdout).hexdigest(),**info))
                rows.flush()
            print(a.split,i,'verified',flush=True)
if __name__=='__main__':
    main()
