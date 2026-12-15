#!/usr/bin/env python3
import argparse,csv,json,subprocess,tempfile,time,sys,os,signal
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from verify import replay
a=argparse.ArgumentParser()
for k in ('tool','bin','setdir','out'):a.add_argument(k,type=Path)
p=a.parse_args()
with tempfile.TemporaryDirectory() as z,p.out.open('w') as f:
  z=Path(z);asset=z/'answer.txt';o=csv.writer(f,lineterminator='\n')
  o.writerow('file seed N K M walls moves elapsed peak_kib'.split())
  for q in csv.DictReader((p.setdir/'meta.csv').open()):
    inp=(p.setdir/'in'/(q['file']+'.txt')).resolve()
    start=time.perf_counter()
    with inp.open('rb') as fi,asset.open('wb') as fo,(z/'stderr').open('wb') as fe:
      with subprocess.Popen([p.bin.resolve()],stdin=fi,stdout=fo,stderr=fe) as child:
        while True:
          pid0,st,usage=os.wait4(child.pid,os.WNOHANG)
          if pid0==child.pid:break
          if time.perf_counter()-start>2.1:
            child.kill();child.wait()
            raise TimeoutError(inp)
          time.sleep(.004)
        child.returncode=os.waitstatus_to_exitcode(st)
        assert child.returncode==0,(inp,child.returncode)
    elapsed=time.perf_counter()-start
    score=replay(inp.read_bytes(),asset.read_bytes())[0]
    v=subprocess.run([p.tool.resolve(),inp,asset,'--no-vis'],cwd=z,capture_output=True,check=True)
    assert v.stdout.strip()==f'Score = {score}'.encode()
    peak=usage.ru_maxrss
    assert elapsed<1.7 and peak<1024*1024
    o.writerow([*(q[k]for k in 'file seed N K M walls'.split()),score,f'{elapsed:.6f}',peak]);f.flush()
