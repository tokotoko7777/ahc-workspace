from pathlib import Path
import argparse,csv,hashlib,re,subprocess,tempfile,time
from bench import replay
def main():
    p=argparse.ArgumentParser()
    for label in ('vis','cases','meta','dest'):p.add_argument(label,type=Path)
    p.add_argument('solvers',nargs='+')
    p.add_argument('--shards',type=int,default=1);p.add_argument('--shard',type=int,default=0)
    p.add_argument('--allow-extra',action='store_true')
    a=p.parse_args()
    runners=[(k,Path(e).resolve()) for k,e in (s.split('=',1) for s in a.solvers)]
    names='case seed n k t x arm score c q rules moves trace wall input_sha output_sha diag'.split()
    with tempfile.TemporaryDirectory() as tmp,a.dest.open('w',newline='') as fp:
        w=csv.DictWriter(fp,fieldnames=names,lineterminator='\n');w.writeheader()
        for i,row in enumerate(csv.DictReader(a.meta.open())):
            if i%a.shards!=a.shard:continue
            case=(a.cases/(row['file']+'.txt')).resolve()
            raw=case.read_bytes();n,k,t=map(int,raw.splitlines()[0].split())
            for name,exe in runners[::(1 if i%2==0 else -1)]:
                started=time.monotonic()
                z=subprocess.run([exe],input=raw,capture_output=True,check=True,timeout=2.4)
                wall=time.monotonic()-started
                assert wall<2,(i,name,wall,z.stderr)
                cost,c,q,rules,moves,trace=replay(raw,z.stdout)
                x=int(row['X'])
                assert x<=moves<=t if a.allow_extra else moves==x,(i,name,x,moves,t)
                dst=Path(tmp)/'out.txt';dst.write_bytes(z.stdout)
                got=subprocess.run([a.vis.resolve(),case,dst],cwd=tmp,check=True,capture_output=True,timeout=6)
                assert [str(cost).encode()]==re.findall(rb'^Score = (\d+)\s*$',got.stdout,re.M),(i,name,cost,got.stdout)
                if b'Q ' in z.stderr:
                    mm=re.search(rb'^Q (.*)$',z.stderr,re.M)
                    if mm:
                        data=list(map(int,mm[1].split()))
                        assert data[2]==cost and data[-1]==trace,(i,name,data,cost,trace)
                w.writerow(dict(case=row['file'],seed=row['seed'],n=n,k=k,t=t,x=x,arm=name,score=cost,c=c,q=q,
                    rules=rules,moves=moves,trace=trace,wall=f'{wall:.8f}',input_sha=hashlib.sha256(raw).hexdigest(),
                    output_sha=hashlib.sha256(z.stdout).hexdigest(),diag=z.stderr.decode().strip().replace('\n','; ')))
                fp.flush()
            if i%40<a.shards:print(i,'OK',flush=True)
if __name__=='__main__':main()
