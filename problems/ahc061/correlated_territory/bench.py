#!/usr/bin/env python3
import csv,os,re,sys,time
from pathlib import Path
from tempfile import TemporaryDirectory
from benchmark import evaluate,sha

def run(tools,base,out,split,n,arms):
    assert split in ('dev','holdout','bare','distributed','alternate')
    start={'dev':61121500,'holdout':61121700,'bare':61122100,'alternate':61121700,'distributed':0}[split]
    hot=base/'search'
    import subprocess
    with TemporaryDirectory() as d,target(out) as f:
        d=Path(d)
        seeds=d/'seeds'
        seeds.write_text(''.join(f'{s}\n' for s in range(start,start+n)))
        subprocess.run([tools/'target/release/gen',seeds,'-d',d/'in'],cwd=d,check=True)
        w=csv.DictWriter(f,fieldnames='group seed M U arm score wall_ms moves input_sha256'.split(),lineterminator='\n')
        w.writeheader()
        for i,s in enumerate(range(start,start+n)):
            p=d/f'in/{i:04d}.txt'
            nn,m,t,u=map(int,p.read_text().splitlines()[0].split())
            assert (nn,t)==(10,100)
            if split=='distributed':assert p.read_bytes()==(tools/f'in/{i:04d}.txt').read_bytes()
            results={}
            for a in arms[i%len(arms):]+arms[:i%len(arms)]:
                if ':' in a:
                    name,opts=a.split(':');binary=d/name
                    binary.write_text(f'#!/usr/bin/env bash\nexec "{hot}" {opts.replace(","," ")}\n')
                    binary.chmod(0o700)
                else:name,binary=a,base/a
                r=evaluate(p,tools/'target/release/tester',binary)
                w.writerow(dict(group=split,seed=s,M=m,U=u,arm=name,score=r['score'],wall_ms=f"{1000*r['wall']:.4f}",moves=r['moves'],input_sha256=sha(p)));f.flush()
                results[name]=r
            if 'old' in results and 'clone' in results:assert results['old']['moves']==results['clone']['moves']
            print(s,{a:r['score'] for a,r in results.items()},flush=True)
def target(p):return p.open('w')
if __name__=='__main__':
    _,tools,base,out,split,n,*arms=sys.argv
    run(Path(tools).resolve(),Path(base).resolve(),Path(out),split,int(n),arms)
