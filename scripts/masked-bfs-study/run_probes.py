#!/usr/bin/env python3
"""Run a tiny correctness tape. It prints no runtime and does not touch formal data."""
import argparse, csv, hashlib, importlib.util, json, os, re, subprocess
from pathlib import Path

IDS54=(('factorA','0000'),('factorE','0000'))
IDS23=('0000','0001')
sha=lambda b:hashlib.sha256(b).hexdigest()

def public54(d):
    lines=d.splitlines(keepends=True)
    n=int(lines[0].split()[0])
    return b''.join(lines[:n+1])

def load23(root):
    spec=importlib.util.spec_from_file_location('replay23',root/'src/replay.py')
    mod=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.replay

def command(args, data=None, env=None):
    return subprocess.run(args,input=data,capture_output=True,check=True,timeout=30,env=env)

def getmeta(csv_path,key):
    return next(r for r in csv.DictReader(csv_path.open()) if r['idx']==key)

def run():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('root054',type=Path)
    p.add_argument('root023',type=Path)
    p.add_argument('build',type=Path)
    p.add_argument('output',type=Path)
    a=p.parse_args()
    R=a.root054.resolve();S=a.root023.resolve();B=a.build.resolve()
    O=a.output.resolve(); O.mkdir(parents=True,exist_ok=False)
    cases=[]
    for sub,i in IDS54:
        d=R/'newdev'/sub
        raw=(d/'in'/f'{i}.txt').read_bytes()
        assert sha(raw)==getmeta(d/'meta.csv',i)['input_sha']
        pub=public54(raw)
        cases.append((54,f'{sub}-{i}',pub,[]))
    t=S/'dev/trace'
    meta={v['file']:v for v in json.loads((t/'manifest.json').read_text())}
    for i in IDS23:
        raw=(t/'in'/f'{i}.txt').read_bytes()
        assert sha(raw)==meta[i]['input_sha']
        parent=t/'parents'/f'{i}.longtail.0.out'
        cases.append((23,i,raw,[parent,'8']))
    replay23=load23(S)
    result=[]
    for problem,i,data,args in cases:
        name=f'{problem}-{i}'
        R={}
        for arm in ('old','stamp'):
            path=O/f'{name}.{arm}.tape'
            status=command([B/f'{arm}{problem}',*args],data,os.environ|{'AHC_MASKED_BFS_TAPE':str(path)})
            (O/f'{name}.{arm}.out').write_bytes(status.stdout)
            (O/f'{name}.{arm}.stderr').write_bytes(status.stderr)
            tape=path.read_bytes()
            assert tape, (problem,i,arm)
            norm={k:int(v) for k,v in re.findall(rb'(turn_[a-zA-Z_]+)=(-?\d+)',status.stderr)
                  if not k.endswith(b'_us')}
            if problem==23:
                assert norm[b'turn_bfs']>0 and norm[b'turn_reuse']>0 and norm.get(b'turn_timeout',0)==0
            R[arm]=dict(tape=tape,out=status.stdout,stats=norm)
        assert R['old']==R['stamp'], (problem,i,
              {k:(sha(v['tape']),sha(v['out']),v['stats']) for k,v in R.items()})
        tape=R['old']['tape']
        direct=command([B/'tape_replay','check'],tape).stdout.strip().decode()
        f=command([B/'tape_replay','fill'],tape).stdout
        s=command([B/'tape_replay','stamp'],tape).stdout
        assert f==s
        if problem==23:
            legal=replay23(data,R['old']['out'])
        else:
            n,ty,tx=map(int,data.splitlines()[0].split())
            pth=[int(x) for x in R['old']['out'].split()]
            assert pth and pth[0]==n//2 and pth[-1]==ty*n+tx and len(set(pth))==len(pth)
            board=b''.join(data.splitlines()[1:])
            assert all(board[v]==46 for v in pth)
            def mand(a,b):return abs(a//n-b//n)+abs(a%n-b%n)
            assert all(mand(a,b)==1 for a,b in zip(pth,pth[1:]))
            legal=['path_edges',len(pth)-1]
        row=dict(problem=problem,case=i,input_sha256=sha(data),tape_sha256=sha(tape),
                 solver_output_sha256=sha(R['old']['out']),exact_labels=direct,
                 projected_labels_sha256=sha(f),legal=legal,
                 stats={k.decode():v for k,v in R['old']['stats'].items()})
        result.append(row)
        print(json.dumps(row),flush=True)
    (O/'summary.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':run()
