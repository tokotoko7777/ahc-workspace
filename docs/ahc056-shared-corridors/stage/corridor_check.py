from __future__ import annotations
import argparse,csv,hashlib,re,subprocess,time
from pathlib import Path
from fixed import replay

def main():
    p=argparse.ArgumentParser()
    p.add_argument('folder',type=Path);p.add_argument('result',type=Path)
    p.add_argument('--base',type=Path,default=Path('bin/fixed-old'))
    p.add_argument('--driver',type=Path,default=Path('bin/corridor-driver'))
    p.add_argument('--vis',type=Path,default=Path('../ahc056_live_state_20261216/tools/tools/target/release/vis'))
    p.add_argument('--only',type=int,default=12);p.add_argument('--repeat',type=int,default=4)
    a=p.parse_args();a.result.mkdir(parents=True,exist_ok=False)
    arms=['trunk','trunk-short','trunk-matched','trunk-old-reroute','trunk-incumbent']
    with (a.result/'result.tsv').open('w') as f:
        print('case\tseed\tarm\tC\tQ\tC+Q\trules\tsteps\twall_s\tjudge\tstdout_sha256\tdiagnostics',file=f,flush=True)
        for k,row in enumerate(csv.DictReader((a.folder/'gen.csv').open())):
            if k>=a.only:break
            stem=row['file'];inp=(a.folder/'in'/(stem+'.txt')).resolve()
            data=inp.read_bytes()
            seq=arms[k%len(arms):]+arms[:k%len(arms)]
            if k&1:seq.reverse()
            for arm in ['base',*seq]:
                path=(a.result/f'{stem}.{arm}.out').resolve()
                cmd=[a.base] if arm=='base' else [a.driver,a.result/f'{stem}.base.out',arm,str(a.repeat)]
                beg=time.perf_counter_ns()
                z=subprocess.run(cmd,input=data,capture_output=True,check=True,timeout=12)
                dt=(time.perf_counter_ns()-beg)/1e9
                path.write_bytes(z.stdout)
                (a.result/f'{stem}.{arm}.err').write_bytes(z.stderr)
                c,q,m,t=replay(data,z.stdout)
                if arm=='base':assert len(t)==int(row['X'])
                assert int(row['X'])<=len(t)<=int(row['T'])
                off=subprocess.run([a.vis.resolve(),inp,path],cwd=a.result,check=True,capture_output=True,timeout=12)
                score=re.search(rb'^Score = (\d+)\s*$',off.stdout,re.M)
                assert score and int(score[1])==c+q,(stem,arm,off.stdout,off.stderr)
                diag=' | '.join(z.stderr.decode().strip().splitlines())
                print(stem,row['seed'],arm,c,q,c+q,m,len(t),f'{dt:.9f}',int(score[1]),hashlib.sha256(z.stdout).hexdigest(),diag,sep='\t',file=f,flush=True)
                print(stem,arm,c+q,len(t),diag,flush=True)
if __name__=='__main__':main()
