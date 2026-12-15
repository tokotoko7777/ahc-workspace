#!/usr/bin/env python3
"""Serial, strict replayer with per-case official verification."""
import csv, hashlib, os, re, subprocess, sys, tempfile, time
from pathlib import Path

def sha(x):
    return hashlib.sha256(x).hexdigest()

def replay(inp,out):
    n,*board=map(int,inp.split())
    assert n==20 and len(board)==n*n
    deck=[]; path=[]; x=y=moves=puts=0
    commands=out.splitlines()
    assert len(commands)<=2*n**3
    for cmd in commands:
        assert cmd in (b'U',b'D',b'L',b'R',b'Z',b'X')
        p=y*n+x
        if cmd==b'Z':
            assert board[p]!=-1
            path.append(p)
            v=board[p];board[p]=-1
            if deck and deck[-1]==v: deck.pop()
            else: deck.append(v)
        elif cmd==b'X':
            assert board[p]==-1 and deck
            board[p]=deck.pop();puts+=1
        else:
            x+=(cmd==b'R')-(cmd==b'L')
            y+=(cmd==b'D')-(cmd==b'U')
            moves+=1
            assert 0<=x<n and 0<=y<n
    assert not deck and board==[-1]*(n*n)
    assert len(path)==n*n+puts and len(commands)==moves+n*n+2*puts
    return moves,n*n+2*n**3-moves,path,puts

def pathhash(path):
    h=1
    for x in path: h=((h^x)*1099511628211)&((1<<64)-1)
    return str(h)

def verify_vis(vis,case,body,wd):
    q=wd/'route.txt'; q.write_bytes(body)
    x=subprocess.run([vis,case,q],cwd=wd,stdout=subprocess.PIPE,check=True,timeout=10)
    return int(re.fullmatch(rb'Score = (\d+)\s*',x.stdout).group(1))

def run(tools,bindir,output,split,count,arms):
    starts={'dev':59121500,'holdout':59121800,'bare':59122100,'repeat':59121800,'released':0}
    seed0=starts[split]
    extra='prefix prefix_hash prefix_us warm path path_hash steps pivots flips blocks spines exchanges transfers nested nested_saved relay_us eval samples base_path base_cost reused neutral'.split()
    fields='set seed arm moves points vis elapsed_us commands puts input_sha256 output_sha256'.split()+extra
    with tempfile.TemporaryDirectory() as td,output.open('w') as f:
        wd=Path(td)
        seeds=wd/'seeds.txt';seeds.write_text(''.join(f'{seed0+i}\n' for i in range(count)))
        subprocess.run([tools/'target/release/gen',seeds,'-d',wd/'in'],cwd=wd,check=True)
        w=csv.DictWriter(f,fieldnames=fields,lineterminator="\n")
        w.writeheader()
        for i in range(count):
            case=wd/f'in/{i:04d}.txt';inp=case.read_bytes()
            if split=='released':assert inp==(tools/f'in/{i:04d}.txt').read_bytes()
            seq=[a for a in arms if '=' not in a]
            seq=seq[i%len(seq):]+seq[:i%len(seq)]
            results={}; prefix=set(); paths={}; hashes={}
            for spec in seq+[a for a in arms if '=' in a]:
                name=spec.split('=')[0];blob=inp
                if '=' in spec:
                    parent=spec.split('=')[1]
                    assert len(paths[parent])==400
                    blob+=b'\n'+(' '.join(map(str,paths[parent]))+'\n').encode()
                    argv=[bindir/'replay',name[-1]]
                elif name in ['old','old-plain','plain']:
                    argv=[bindir/name]
                else:
                    argv=[bindir/('search0' if name.startswith('slow') else 'search')]+name.split('_')[1:]
                t=time.monotonic_ns()
                a=subprocess.run(argv,input=blob,cwd=wd,timeout=5,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True)
                us=(time.monotonic_ns()-t)//1000
                moves,points,path,puts=replay(inp,a.stdout)
                official=verify_vis(tools/'target/release/vis',case,a.stdout,wd)
                assert points==official and moves==int(re.search(rb'Moves = (\d+)',a.stderr).group(1))
                info=dict(re.findall(r'(\w+)=(\d+)',a.stderr.decode()))
                if 'prefix_hash' in info:prefix.add(info['prefix_hash'])
                if 'transfers' in info:assert int(info['transfers'])==puts
                if '=' in spec:assert info['path_hash']==pathhash(paths[parent])
                if name=='old':prefix.add(pathhash(path))
                if 'path_hash' in info and not puts:assert info['path_hash']==pathhash(path)
                paths[name]=path;hashes[name]=sha(a.stdout)
                results[name]=moves
                w.writerow(dict(set=split,seed=seed0+i,arm=name,moves=moves,points=points,vis=official,
                  elapsed_us=us,commands=len(a.stdout.splitlines()),puts=puts,input_sha256=sha(inp),output_sha256=hashes[name],**info));f.flush()
                assert us<2000000,(seed0+i,name,us)
            assert len(prefix)<=1,(seed0+i,prefix)
            if 'old' in hashes and 'warm_0' in hashes:assert hashes['old']==hashes['warm_0']
            print(seed0+i,results,flush=True)
if __name__=='__main__':
    _,tools,bindir,output,split,count,*arms=sys.argv
    run(Path(tools).resolve(),Path(bindir).resolve(),Path(output),split,int(count),arms)
