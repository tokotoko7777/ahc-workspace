from __future__ import annotations
import argparse,csv,hashlib,re,subprocess,sys,time
from pathlib import Path

def replay(data,out):
    lines=data.splitlines();n,k,t=map(int,lines[0].split())
    h,v=lines[1:n+1],lines[n+1:2*n]
    goals=[tuple(map(int,r.split())) for r in lines[2*n:]]
    assert len(goals)==k
    rows=out.splitlines();c,q,m=map(int,rows[0].split())
    assert 1<=c<=n**4 and 1<=q<=n**4 and 0<=m<=t and len(rows)==n+m+1
    board=[list(map(int,r.split())) for r in rows[1:n+1]]
    assert all(len(row)==n and all(0<=a<c for a in row) for row in board)
    rules={}
    for line in rows[n+1:]:
        a,b,g,s,d=line.split()
        a,b,g,s=map(int,(a,b,g,s))
        assert 0<=a<c and 0<=g<c and 0<=b<q and 0<=s<q and (a,b) not in rules
        rules[a,b]=(g,s,b'UDLRS'.index(d))
    who=1
    y,x=goals[0];st=0;trace=[]
    while len(trace)<t and who<k:
        u=board[y][x]
        if (u,st) not in rules:break
        a,ns,d=rules[u,st]
        trace.append((y,x,d,st,u))
        board[y][x]=a;st=ns
        if d==0 and y>0 and v[y-1][x]==48:y-=1
        elif d==1 and y+1<n and v[y][x]==48:y+=1
        elif d==2 and x>0 and h[y][x-1]==48:x-=1
        elif d==3 and x+1<n and h[y][x]==48:x+=1
        if (y,x)==goals[who]:who+=1
    assert who==k,(who,k,len(trace),t)
    return c,q,m,trace

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('folder',type=Path)
    ap.add_argument('output',type=Path)
    ap.add_argument('--base',type=Path,default=Path('bin/fixed-old'))
    ap.add_argument('--driver',type=Path,default=Path('bin/driver'))
    ap.add_argument('--vis',type=Path,default=Path('../ahc056_live_state_20261216/tools/tools/target/release/vis'))
    ap.add_argument('--only',type=int,default=8)
    ap.add_argument('--count',type=int,default=384)
    ap.add_argument('--arms',nargs='+',default=['color-coloring','state-coloring','global','color','state'])
    a=ap.parse_args();a.output.mkdir(parents=True,exist_ok=False)
    result=a.output/'result.tsv'
    records=list(csv.DictReader((a.folder/'gen.csv').open()))
    with result.open('w') as f:
        print('case\tseed\tarm\tC\tQ\tC+Q\trules\tsteps\tpath_sha256\twall_s\tjudge\tstdout_sha256\tdiagnostics',file=f,flush=True)
        for z,item in enumerate(records[:a.only]):
            stem=item['file'];path=(a.folder/'in'/(stem+'.txt')).resolve()
            data=path.read_bytes();armed=a.arms[z%len(a.arms):]+a.arms[:z%len(a.arms)] if a.arms else []
            if z&1:armed=armed[::-1]
            for k in ['base',*armed]:
                outf=(a.output/f'{stem}.{k}.out').resolve()
                errf=(a.output/f'{stem}.{k}.err')
                args=[a.base] if k=='base' else [a.driver,a.output/f'{stem}.base.out',k,str(a.count)]
                begin=time.perf_counter_ns()
                run=subprocess.run(args,input=data,capture_output=True,check=True,timeout=12)
                elapsed=(time.perf_counter_ns()-begin)/1e9
                outf.write_bytes(run.stdout);errf.write_bytes(run.stderr)
                cv,qv,m,tr=replay(data,run.stdout)
                if k=='base':ref=tr
                assert len(tr)==int(item['X'])
                assert all(x[:3]==y[:3] for x,y in zip(ref,tr,strict=True))
                if k.startswith('state'):assert all(x[4]==y[4] for x,y in zip(ref,tr,strict=True))
                if k.startswith('color'):assert all(x[3]==y[3] for x,y in zip(ref,tr,strict=True))
                # Official vis writes a standalone SVG; contain it in work folder.
                raw=subprocess.run([a.vis.resolve(),path,outf],cwd=a.output,check=True,capture_output=True,timeout=12)
                mt=re.search(rb'^Score = (\d+)\s*$',raw.stdout,re.M)
                assert mt and int(mt[1])==cv+qv,(path,k,raw.stdout,raw.stderr)
                ph=hashlib.sha256(str([x[:3] for x in tr]).encode()).hexdigest()
                diag=' | '.join(run.stderr.decode().strip().splitlines())
                print(stem,item['seed'],k,cv,qv,cv+qv,m,len(tr),ph,f'{elapsed:.9f}',int(mt[1]),hashlib.sha256(run.stdout).hexdigest(),diag,sep='\t',file=f,flush=True)
                print(stem,k,cv+qv,f'{elapsed:.3f}',diag,flush=True)
if __name__=='__main__':main()
