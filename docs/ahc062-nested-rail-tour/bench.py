#!/usr/bin/env python3
import csv,hashlib,re,subprocess,sys,tempfile,time
from pathlib import Path
from replay_prior import replay

def sha(b):return hashlib.sha256(b).hexdigest()
def main(tools,bindir,out,split,n,arms):
    start={'dev':62121500,'holdout':62121700,'bare':62122100,'distributed':0}[split]
    with tempfile.TemporaryDirectory() as tmp,out.open('w') as f:
        w=Path(tmp)
        seedpath=w/'seeds.txt'
        seedpath.write_text(''.join(f'{s}\n' for s in range(start,start+n)))
        subprocess.run([tools/'target/release/gen',seedpath,'-d',w/'in'],cwd=w,check=True)
        info='base lanes flags built states trials3 moves3 init raw trials accepted endpoint'.split()
        fields='set seed arm score elapsed_us input_sha256 output_sha256'.split()+info
        writer=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');writer.writeheader()
        inputs=set()
        for i in range(n):
            case=w/f'in/{i:04d}.txt';data=case.read_bytes();h=sha(data)
            assert h not in inputs;inputs.add(h)
            if split=='distributed':assert data==(tools/f'in/{i:04d}.txt').read_bytes()
            results={};outputs={};base=set()
            for spec in arms[i%len(arms):]+arms[:i%len(arms)]:
                label,_,args=spec.partition(':')
                argv=[bindir/(('search' if label.startswith('slow') else 'search2') if args else label),*(args.split(',') if args else ())]
                begin=time.monotonic_ns()
                p=subprocess.run(argv,input=data,cwd=w,capture_output=True,check=True,timeout=3)
                us=(time.monotonic_ns()-begin)//1000
                assert us<3000000
                score,raw=replay(data,p.stdout)
                q=w/'answer.txt';q.write_bytes(p.stdout)
                j=subprocess.run([tools/'target/release/vis',case,q],cwd=w,capture_output=True,check=True,timeout=10)
                assert j.stdout.strip()==f'Score = {score}'.encode(),j.stdout
                tags=dict(re.findall(r'(\w+)=(\d+)',p.stderr.decode()));assert int(tags['raw'])==raw
                base.add(int(tags.get('base',tags['init'])))
                outputs[label]=sha(p.stdout);results[label]=score
                writer.writerow(dict(set=split,seed=start+i,arm=label,score=score,elapsed_us=us,input_sha256=h,output_sha256=outputs[label],**tags));f.flush()
            assert len(base)==1
            if 'old' in outputs and 'clone' in outputs:assert outputs['old']==outputs['clone']
            if 'clone' in outputs and 'filter' in outputs:assert outputs['clone']==outputs['filter']
            print(start+i,results,flush=True)
if __name__=='__main__':
    _,tools,bin,out,split,n,*arms=sys.argv
    main(Path(tools).resolve(),Path(bin).resolve(),Path(out),split,int(n),arms)
