#!/usr/bin/env python3
import csv,hashlib,re,subprocess,sys,tempfile,time
from pathlib import Path
from benchmark import replay

def run(tools,bin,out,split,n,arms):
    begin={'dev':63121500,'holdout':63121700,'bare':63122100,'alternate':63121700,'distributed':0}[split]
    vis=tools/'target/release/vis'
    with tempfile.TemporaryDirectory() as t,out.open('w') as f:
        w=Path(t);seeds=w/'seeds.txt'
        seeds.write_text(''.join(f'{s}\n' for s in range(begin,begin+n)))
        subprocess.run([tools/'target/release/gen',seeds,'-d',w/'in'],cwd=w,check=True)
        fields='set seed N M C arm cost bites moves perfect elapsed_us warm states children repairs escaped passes recoveries recovered length errors missing input_sha256 output_sha256'.split()
        writer=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');writer.writeheader()
        for i in range(n):
            case=w/f'in/{i:04d}.txt';data=case.read_bytes()
            N,M,C=map(int,data.splitlines()[0].split())
            if split=='distributed':assert data==(tools/f'in/{i:04d}.txt').read_bytes()
            results={};hashes={};warm=set()
            for a in arms[i%len(arms):]+arms[:i%len(arms)]:
                label,_,ops=a.partition(':')
                argv=[bin/'search',*ops.split(',')] if ops else [bin/label]
                t=time.monotonic_ns()
                p=subprocess.run(argv,input=data,cwd=w,capture_output=True,check=True,timeout=2)
                us=(time.monotonic_ns()-t)//1000
                assert us<2000000
                k=replay(data,p.stdout)
                assert int(re.search(rb'^Cost = (\d+)$',p.stderr,re.M)[1])==k['cost']
                q=w/'output.txt';q.write_bytes(p.stdout)
                j=subprocess.run([vis,case,q],cwd=w,capture_output=True,check=True,timeout=10)
                assert j.stdout.strip()==f"Score = {k['cost']}".encode(),j.stdout
                k.pop('score')
                counters=re.search(rb'^counters (.+)$',p.stderr,re.M)
                tags=dict(zip('warm states children repairs escaped passes recoveries recovered'.split(),map(int,counters[1].split()))) if counters else {}
                if tags:warm.add(tags['warm'])
                if label in ('old','clone'):warm.add(k['cost'])
                hashes[label]=hashlib.sha256(p.stdout).hexdigest()
                results[label]=k['cost']
                writer.writerow(dict(set=split,seed=begin+i,N=N,M=M,C=C,arm=label,elapsed_us=us,**k,**tags,input_sha256=hashlib.sha256(data).hexdigest(),output_sha256=hashes[label]))
                f.flush()
            assert len(warm)<=1,(begin+i,warm)
            if 'old' in hashes and 'clone' in hashes:assert hashes['old']==hashes['clone']
            print(begin+i,results,flush=True)
if __name__=='__main__':
    _,tools,bin,out,split,n,*arms=sys.argv
    run(Path(tools).resolve(),Path(bin).resolve(),Path(out),split,int(n),arms)
