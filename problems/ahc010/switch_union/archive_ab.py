#!/usr/bin/env python3
"""Direct comparison with the previously saved strongest default+patch variant."""
import csv,hashlib,json,re,subprocess,sys,time
from pathlib import Path
from benchmark import replay

def main():
    gen,vis,out,old,new,seedfile=[Path(p).resolve() for p in sys.argv[1:7]]
    out.mkdir(parents=True,exist_ok=True)
    if (out/'scores.csv').exists():raise ValueError('need empty output folder')
    seeds=[int(s) for s in seedfile.read_text().split()]
    subprocess.run([gen,seedfile],cwd=out,check=True,timeout=10)
    ans=out/'answer.txt'
    manifest={'gen':hashlib.sha256(gen.read_bytes()).hexdigest(),
              'vis':hashlib.sha256(vis.read_bytes()).hexdigest(),
              'binaries':{b.name:hashlib.sha256(b.read_bytes()).hexdigest() for b in (old,new)},
              'inputs':{}}
    with (out/'scores.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow('seed arm score L1 L2 ms left right iters_left iters_right patches_left patches_right output_sha256'.split())
        for i,s in enumerate(seeds):
            p=out/'in'/f'{i:04}.txt';inp=p.read_bytes()
            manifest['inputs'][str(s)]=hashlib.sha256(inp).hexdigest()
            programs=[('archive',old),('switch_union',new)]
            if i%2:programs.reverse()
            result={}
            for k,v in programs:
                t=time.perf_counter()
                run=subprocess.run([v],input=inp,capture_output=True,check=True,timeout=2)
                ms=(time.perf_counter()-t)*1000
                a,l1,l2=replay(inp,run.stdout)
                ans.write_bytes(run.stdout)
                q=subprocess.run([vis,p,ans],cwd=out,check=True,capture_output=True,text=True)
                if q.stdout.strip()!=f'Score = {a}' or ms>=1950:raise ValueError((s,k,a,ms,q.stdout))
                if k=='archive':
                    stats=run.stderr.decode().splitlines()
                    d={k:int(x)for k,x in re.findall(r'([a-z]+)=(\d+)',stats[0])}
                    guarantee=d['jl']*d['jr']
                    extra=[d['jl'],d['jr'],'','',d['lp'],d['rp']]
                else:
                    d=json.loads(run.stderr)
                    if (d['score'],d['L1'],d['L2'])!=(a,l1,l2):raise ValueError('internal score')
                    guarantee=d['patch_left']*d['patch_right']
                    extra=[d[x]for x in ('patch_left','patch_right','iters_left','iters_right','patches_left','patches_right')]
                if a<guarantee:raise ValueError('lost protected half')
                w.writerow([s,k,a,l1,l2,round(ms,3),*extra,hashlib.sha256(run.stdout).hexdigest()])
                f.flush()
                result[k]=a,l1,l2
            print(s,result,flush=True)
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')

if __name__=='__main__':
    main()

