#!/usr/bin/env python3
"""AHC015 strict interactive runner plus independent score replay and official vis."""
import argparse
from collections import deque
import csv
from hashlib import sha256
import os
from pathlib import Path
import re
import resource
import select
import statistics
import subprocess
import tempfile
import time

DIRECTIONS = b"FBLR"
N = 10


def load(data):
    a = list(map(int, data.split()))
    if len(a) != 200 or any(x not in (1,2,3) for x in a[:100]):
        raise ValueError("wrong official input format")
    if not all(1 <= a[100+i] <= 100-i for i in range(100)):
        raise ValueError("illegal input position")
    return a[:100], a[100:]


def shifted(old, command):
    # Different from the solver's packed loop: repeatedly settle by unit moves.
    board = [row.copy() for row in old]
    dr, dc = {ord('F'):(-1,0),ord('B'):(1,0),ord('L'):(0,-1),ord('R'):(0,1)}[command]
    changed = True
    while changed:
        changed = False
        for i in range(N):
            for j in range(N):
                x,y=i+dr,j+dc
                if board[i][j] and 0 <= x < N and 0 <= y < N and not board[x][y]:
                    board[x][y],board[i][j]=board[i][j],0
                    changed=True
    return board


def replay(flavors, ranks, decisions):
    if len(decisions)!=100 or any(d not in DIRECTIONS for d in decisions):
        raise ValueError("expected exactly 100 tilt directions")
    board=[[0]*N for _ in range(N)]
    for fc,r,d in zip(flavors,ranks,decisions):
        blanks=[(i,j) for i in range(N) for j in range(N) if board[i][j]==0]
        i,j=blanks[r-1]
        board[i][j]=fc
        board=shifted(board,d)
    seen=set()
    squares=0
    big=[0,0,0,0]
    comps=[0,0,0,0]
    numerator=[0,0,0,0]
    for i in range(N):
        for j in range(N):
            if (i,j) in seen:
                continue
            color=board[i][j]
            assert color
            seen.add((i,j));q=deque([(i,j)]);size=0
            while q:
                x,y=q.popleft();size+=1
                for a,b in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
                    if 0<=a<N and 0<=b<N and (a,b) not in seen and board[a][b]==color:
                        seen.add((a,b));q.append((a,b))
            squares+=size*size;big[color]=max(big[color],size)
            comps[color]+=1;numerator[color]+=size*size
    counts=[flavors.count(i) for i in range(1,4)]
    den=sum(x*x for x in counts)
    score=(2*1_000_000*squares+den)//(2*den)
    out=dict(score=score,squares=squares,den=den)
    for i in range(1,4):
        out.update({f'count{i}':counts[i-1],f'max{i}':big[i],f'comp{i}':comps[i],f'squares{i}':numerator[i]})
    return out


def user_cpu():
    r=resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime


def dialogue(cmd, flavors, ranks):
    result=bytearray()
    latencies=[]
    with tempfile.TemporaryFile() as diag:
        t0=time.perf_counter();c0=user_cpu()
        proc=subprocess.Popen([cmd],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=diag,bufsize=0)
        try:
            proc.stdin.write((' '.join(map(str,flavors))+'\n').encode())
            for turn,r in enumerate(ranks):
                # There is never a future drop in the child input buffer.
                begun=time.perf_counter()
                proc.stdin.write(f"{r}\n".encode())
                line=bytearray()
                while b'\n' not in line:
                    remaining=t0+2.3-time.perf_counter()
                    if remaining<=0 or not select.select([proc.stdout],[],[],remaining)[0]:
                        raise TimeoutError(f'no flushed answer on turn {turn}')
                    x=os.read(proc.stdout.fileno(),16)
                    if not x: raise ValueError(f'solver exited on turn {turn}')
                    line.extend(x)
                    if len(line)>3: raise ValueError(f'unexpected extra output on turn {turn}: {line!r}')
                if bytes(line) not in (b'F\n',b'B\n',b'L\n',b'R\n'):
                    raise ValueError(f'invalid answer on turn {turn}: {line!r}')
                result.append(line[0]);latencies.append(time.perf_counter()-begun)
            proc.stdin.close()
            proc.wait(timeout=max(0.03,t0+2.3-time.perf_counter()))
            if proc.returncode or proc.stdout.read():
                raise ValueError(f'nonzero exit code {proc.returncode} or output after turn 100')
        finally:
            if proc.poll() is None:
                proc.kill();proc.wait()
        wall=time.perf_counter()-t0;cpu=user_cpu()-c0
        diag.seek(0);report=diag.read()
    if wall>=2:
        raise TimeoutError(f'over 2 seconds of interactive wall time ({wall:.6f}s)')
    fields={key.decode():int(val) for key,val in re.findall(rb'([a-z_a-z0-9]+)=([0-9]+)',report)}
    return bytes(result),wall,cpu,max(latencies),fields


def measure(args):
    if args.cpu is not None:os.sched_setaffinity(0,{args.cpu})
    vis=args.vis.resolve()
    arms=dict((k,Path(v).resolve()) for k,v in (item.split('=',1) for item in args.arm))
    seeds=list(map(int,args.seeds.read_text().split()))
    rows=[]
    with tempfile.TemporaryDirectory(prefix='ahc015-vis-') as d:
        folder=Path(d)
        for i,seed in enumerate(seeds):
            board=(args.inputs/f'{i:04}.txt').resolve()
            data=board.read_bytes()
            flavors,ranks=load(data)
            order=list(arms)
            order=order[i%len(arms):]+order[:i%len(arms)]
            action_by_arm={}
            for a in order:
                ans,wall,cpu,peak,diag=dialogue(arms[a],flavors,ranks)
                actual=replay(flavors,ranks,ans)
                if "raw" in diag and diag.pop("raw") != actual["squares"]:
                    raise ValueError((a,seed,'solver raw mismatch',actual))
                txt=b'\n'.join(bytes((c,)) for c in ans)+b'\n'
                out=folder/'out.txt';out.write_bytes(txt)
                rust=subprocess.run([vis,board,out],cwd=folder,check=True,capture_output=True,text=True).stdout.strip()
                if rust != f"Score = {actual['score']}":
                    raise ValueError((a,seed,'independent and Rust scores differ',rust,actual))
                entry=dict(seed=seed,arm=a,wall=f'{wall:.6f}',cpu=f'{cpu:.6f}',max_turn=f'{peak:.6f}',
                           action_sha=sha256(ans).hexdigest(),**actual,**diag)
                rows.append(entry);action_by_arm[a]=ans
                if args.save:
                    sub=args.save/a;sub.mkdir(parents=True,exist_ok=True);(sub/f'{i:04}.txt').write_bytes(txt)
                print(seed,a,actual['score'],entry['wall'],diag.get('placements',''),diag.get('changed',''),flush=True)
            if args.identical:
                x,y=args.identical.split(',')
                if action_by_arm[x]!=action_by_arm[y]:
                    raise ValueError((seed,'action traces differ between equivalent implementations',x,y))
    rows.sort(key=lambda r:(seeds.index(r['seed']),list(arms).index(r['arm'])))
    columns=list(dict.fromkeys(k for row in rows for k in row))
    with args.out.open('w',newline='') as stream:
        wr=csv.DictWriter(stream,fieldnames=columns);wr.writeheader();wr.writerows(rows)
    base=next(iter(arms))
    score={r['seed']: r['score'] for r in rows if r['arm']==base}
    for a in arms:
        rr=[r for r in rows if r['arm']==a]
        dd=[r['score']-score[r['seed']] for r in rr]
        print('summary',a,'cases',len(rr),'score',sum(r['score'] for r in rr),
              'W/T/L',[sum((x>0)-(x<0)==w for x in dd) for w in (1,0,-1)],
              'median cpu',statistics.median(float(r['cpu']) for r in rr),
              'max wall',max(r['wall'] for r in rr),flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cpu',type=int)
    p.add_argument('--vis',type=Path,required=True)
    p.add_argument('--seeds',type=Path,required=True)
    p.add_argument('--inputs',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--arm',action='append',required=True)
    p.add_argument('--save',type=Path)
    p.add_argument('--identical')
    measure(p.parse_args())

