"""Standalone local reproduction of the AHC023 exact phase-stock change."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import time
try:
    import resource
except ImportError:
    resource=None
from replay import replay

DIR=Path(__file__).resolve().parent
def sh(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('mode',choices=['fixed','equal','verify-package'])
    p.add_argument('--gen',type=Path,help='official release generator, alternatively supply --inputs')
    p.add_argument('--vis',type=Path,help='official release scorer')
    p.add_argument('--inputs',type=Path,help='pre-existing directory of old cases named as REPRODUCE_PINS.json')
    p.add_argument('--baseline',type=Path,help='the frozen V3 main.cpp (required for equal)')
    p.add_argument('--work',type=Path,help='new output directory for receipts and built programs')
    p.add_argument('--cpu',type=int,help='optional Linux CPU affinity, e.g. --cpu 8')
    p.add_argument('--cxx',default='g++')
    q=p.parse_args()
    pin=json.loads((DIR/'REPRODUCE_PINS.json').read_text())
    for f,h in pin['files'].items():
        if sh(DIR/f)!=h:p.error("package file digest mismatch: "+f)
    if q.mode=='verify-package':
        print('source and verifier digests match; no input or solver was run')
        return
    if q.vis is None or q.work is None or (q.gen is None)==(q.inputs is None):
        p.error('use --vis, --work, and exactly one of --gen or --inputs')
    if q.mode=='equal' and (q.baseline is None or sh(q.baseline)!=pin['baseline_source']):
        p.error('equal requires the input-pinned frozen V3 baseline file')
    if q.cpu is not None:
        if not hasattr(os,'sched_setaffinity'):p.error('this operating system does not support this affinity option')
        os.sched_setaffinity(0,{q.cpu})
    work=q.work.resolve();work.mkdir()
    if q.gen:
        inputs=work/'in';inputs.mkdir()
        subprocess.run([q.gen.resolve(),'--dir',inputs,DIR/(q.mode+'_old_seeds.txt')],check=True)
    else:inputs=q.inputs.resolve()
    files=[(inputs/x['input_file'],x) for x in pin[q.mode]]
    for f,expected in files:
        if sh(f)!=expected['input_sha']:p.error('input digest mismatch: '+str(f))
    sources=[DIR/x for x in ['fixed_orig32.cpp','fixed_compact16.cpp','fixed_simd16.cpp']] if q.mode=='fixed' else [q.baseline.resolve(),DIR/'solver.cpp']
    names=['orig32','scalar16','simd16'] if q.mode=='fixed' else ['v3','simd16']
    for name,src in zip(names,sources):
        subprocess.run([q.cxx,'-std=gnu++23',src,'-o',work/name],check=True)
    summary=[]
    for i,(inp,item) in enumerate(files):
        original=None
        for rep in range(2):
            for a in range(len(names)):
                role=names[(i+rep+a)%len(names)]
                case=work/item['old_name']/f'{rep}-{role}';case.mkdir(parents=True,exist_ok=False)
                arg=[str(work/role)]
                if q.mode=='fixed':arg+=['0','-10000','-120000']
                before=resource.getrusage(resource.RUSAGE_CHILDREN) if resource else None
                now=time.perf_counter_ns()
                with inp.open('rb') as fi,(case/'out.txt').open('xb') as fo,(case/'stderr.txt').open('xb') as fe:
                    subprocess.run(arg,stdin=fi,stdout=fo,stderr=fe,check=True,timeout=10 if q.mode=='fixed' else 2.0)
                wall=(time.perf_counter_ns()-now)/1e6
                cpu=None
                if before is not None:
                    after=resource.getrusage(resource.RUSAGE_CHILDREN)
                    cpu=1000*(after.ru_utime+after.ru_stime-before.ru_utime-before.ru_stime)
                if q.mode=='equal' and wall>=1900:
                    print('Runtime cap crossed; keep receipts and stop:',item['old_name'],rep,role,wall,flush=True)
                    return
                tape=(case/'out.txt').read_bytes()
                score,area,*_=replay(inp.read_bytes(),tape);assert score==area*25
                native=subprocess.run([q.vis.resolve(),inp,case/'out.txt'],cwd=case,capture_output=True,check=True,timeout=10)
                assert native.stdout==f'Score = {score}\n'.encode(),'official scorer disagreed'
                diag={k.decode():int(v) for k,v in re.findall(rb'([a-z_]+)=(\d+)',(case/'stderr.txt').read_bytes())}
                expected=(hashlib.sha256(tape).hexdigest(),*[diag.get(v) for v in ('steps','connected_steps','connected_start','connected_best','connected_kept','connected_up')])
                if q.mode=='fixed':
                    assert expected[1:3]==(10000,120000)
                    assert original is None or expected==original
                    original=expected
                row=dict(file=item['old_name'],d=item['d'],rep=rep,role=role,score=score,out_sha256=expected[0],wall_ms=round(wall,4),
                      cpu_ms=None if cpu is None else round(cpu,4),warm_steps=expected[1],connected_steps=expected[2],
                      connected_us=diag.get('connected_profile_us'))
                (case/'RESULT.json').write_text(json.dumps(row,indent=2,sort_keys=True)+'\n')
                summary.append(row)
        print(item['old_name'],'all matched runs legal',flush=True)
    with (work/'results.csv').open('x',newline='') as fo:
        w=csv.DictWriter(fo,list(summary[0]),lineterminator='\n');w.writeheader();w.writerows(summary)
    print('Matched local scores:',len(summary),'; receipts saved to',work)
if __name__=='__main__':main()
