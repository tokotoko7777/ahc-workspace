#!/usr/bin/env python3
"""Sequential official gen and vis plus distinct primitive grid replay."""
import argparse,csv,hashlib,io,pathlib,re,subprocess,time

GROUP={"dev":(420202615,8),"holdout":(420204715,24),"bare":(420206815,4)}
TAIL="common passes complete offers cached cover_states cover_improved cover_steps".split()
def replay(inp,out):
    parts=inp.decode().split()
    n=int(parts[0]);b=[list(s) for s in parts[1:]]
    assert n==20 and len(b)==n and all(len(s)==n for s in b)
    def count(c):return sum(r.count(c) for r in b)
    original=count('o')
    rows=[line.split() for line in out.decode().splitlines() if line.strip()]
    assert len(rows)<=4*n*n
    for d,i in rows:
        i=int(i)
        assert 0<=i<n and d in ('U','D','L','R')
        if d=='L':b[i]=b[i][1:]+['.']
        elif d=='R':b[i]=['.']+b[i][:-1]
        elif d=='U':
            for j in range(n-1):b[j][i]=b[j+1][i]
            b[-1][i]='.'
        else:
            for j in range(n-1,0,-1):b[j][i]=b[j-1][i]
            b[0][i]='.'
    lost=original-count('o');left=count('x')
    score=(8*n*n-len(rows)) if not (lost or left) else 4*n*n-n*(left+lost)
    return score,len(rows),left,lost

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('tools',type=pathlib.Path);p.add_argument('run',type=pathlib.Path)
    p.add_argument('group',choices=GROUP);p.add_argument('--arms',required=True)
    p.add_argument('--cpu',default='7');p.add_argument('--label');p.add_argument('--start',type=int,default=0)
    p.add_argument('--published',type=pathlib.Path,required=True)
    p.add_argument('--previous',type=pathlib.Path,action='append',default=[])
    acc=p.parse_args()
    run=acc.run.resolve();tool=acc.tools.resolve()
    folder=run/(acc.label or acc.group);folder.mkdir(parents=True,exist_ok=True)
    a,n=GROUP[acc.group]
    seeds=list(range(a,a+n))
    other=set(map(int,acc.published.read_text().split()))
    for old in acc.previous:
        with old.open() as f:other|={int(r['seed']) for r in csv.DictReader(f)}
    assert set(seeds).isdisjoint(other)
    (folder/'seeds.txt').write_text(''.join(f'{s}\n' for s in seeds))
    gen=subprocess.check_output([str(tool/'gen'),str(folder/'seeds.txt'),'--verbose','--dir',str(folder/'in')],text=True)
    arms=acc.arms.split(',')
    pin=[] if acc.cpu=='none' else ['taskset','-c',acc.cpu]
    fields='group file seed input_hash output_hash arm score turns left lost wall_s base checks'.split()+TAIL
    with (folder/'results.csv').open('w',newline='') as f, (folder/'snapshots.csv').open('w',newline='') as sf:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
        sw=csv.writer(sf);sw.writerow(['seed','remain','rank','spent','greedy','full','last','parallel','incumbent','board_hash'])
        for j,row in enumerate(csv.DictReader(io.StringIO(gen))):
            if j<acc.start:continue
            fi=folder/'in'/(row['file']+'.txt')
            inp=fi.read_bytes();prefix={}
            for arm in arms[j%len(arms):]+arms[:j%len(arms)]:
                start=time.perf_counter()
                ans=subprocess.run(pin+[str(run/arm)],input=inp,capture_output=True,timeout=2.7,check=True)
                dt=time.perf_counter()-start
                assert dt<2.0,(row,arm,dt)
                fo=folder/f'{row["file"]}-{arm}.out';fo.write_bytes(ans.stdout)
                fl=folder/f'{row["file"]}-{arm}.stderr';fl.write_bytes(ans.stderr)
                so=subprocess.check_output(pin+[str(tool/'vis'),str(fi),str(fo)],cwd=folder,text=True)
                m=re.fullmatch(r'Score = (\d+)\s*',so)
                score,turns,left,lost=replay(inp,ans.stdout)
                assert m and score==int(m[1]) and (left,lost)==(0,0),(row,arm,score,so)
                vals=re.search(rb'base=(\d+) turns=(\d+) checks=(\d+)',ans.stderr)
                if vals:assert int(vals[2])==turns
                payload={'base':int(vals[1]),'checks':int(vals[3])} if vals else {}
                raw=re.search(rb'(?m)^tail ([\d ]+)$',ans.stderr)
                if raw:
                    payload.update(dict(zip(TAIL,map(int,raw[1].split()),strict=True)))
                    prefix[arm]=payload['common']
                elif arm=='saved_prep':prefix[arm]=turns
                assert len(set(prefix.values()))<=1,(row,arm,prefix)
                for ss in re.findall(rb'(?m)^snapshot ([\d ]+)$',ans.stderr):
                    sw.writerow([row['seed'],*map(int,ss.split())])
                sf.flush()
                w.writerow({'group':acc.group,**row,'input_hash':hashlib.sha256(inp).hexdigest(),
                 'output_hash':hashlib.sha256(ans.stdout).hexdigest(),'arm':arm,'score':score,'turns':turns,
                 'left':left,'lost':lost,'wall_s':f'{dt:.6f}',**payload});f.flush()
                print(f'{acc.group}/{row["file"]} {arm:14} {turns:>4} {dt:.3f}s '
                      f'first {payload.get("common",0)} pass {payload.get("complete",0)} '
                      f'up {payload.get("cover_improved",0)}/{payload.get("offers",0)}',flush=True)
if __name__=='__main__':main()
