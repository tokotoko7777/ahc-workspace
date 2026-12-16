import argparse,csv,hashlib,math,re,subprocess as sp,tempfile,time
from pathlib import Path
def replay(inp,out):
 n0=inp.decode().split();n=int(n0[0]);assert n==20
 cards=list(map(int,n0[1:401]));e=n0[401:421];s=n0[421:]
 assert sorted(cards)==list(range(400))
 lines=out.decode().splitlines();assert len(lines)<=100000
 for op in lines:
  d,r,c,h,w=op.split();r,c,h,w=map(int,(r,c,h,w))
  assert 0<=r<r+h<=n and 0<=c<c+w<=n and d in ('V','H')
  for y in range(r,r+h):assert '1' not in e[y][c:c+w-1]
  for y in range(r,r+h-1):assert '1' not in s[y][c:c+w]
  if d=='V':
   assert h%2==0;dy=h//2;dx=0
  else:
   assert w%2==0;dy=0;dx=w//2
  for y in range(r,r+h-dy):
   for x in range(c,c+w-dx):
    a=y*n+x;b=a+dy*n+dx
    cards[a],cards[b]=cards[b],cards[a]
 good=sum(p==v for p,v in enumerate(cards))
 assert good==400 and len(lines)>0
 return len(lines),400+math.floor(1e6*math.log2(100000/len(lines))+0.5)
def main():
 p=argparse.ArgumentParser()
 p.add_argument('vis',type=Path);p.add_argument('inputs',type=Path);p.add_argument('seeds',type=Path);p.add_argument('result',type=Path)
 p.add_argument('arms',type=Path,nargs='+');p.add_argument('--cpu',type=int,default=7)
 a=p.parse_args()
 cols='seed file input_sha output_sha arm turns score elapsed_ms warm sweeps finishes escapes prefix exact_before fused canceled'.split()
 vis=a.vis.resolve();arms=[x.resolve() for x in a.arms]
 with tempfile.TemporaryDirectory() as d,a.result.open('w',newline='') as f:
  o=Path(d)/'answer.txt';w=csv.DictWriter(f,fieldnames=cols);w.writeheader()
  for k,seed in enumerate(a.seeds.read_text().split()):
   case=(a.inputs/f'{k:04}.txt').resolve();x=case.read_bytes()
   for arm in arms[k%len(arms):]+arms[:k%len(arms)]:
    start=time.monotonic()
    a0=sp.run(['taskset','-c',str(a.cpu),str(arm)],capture_output=True,input=x,timeout=2,check=True)
    ms=(time.monotonic()-start)*1000
    t,s=replay(x,a0.stdout);o.write_bytes(a0.stdout)
    v=sp.check_output([vis,case,o],cwd=d,text=True,timeout=5).strip()
    assert ms<2000 and v==f'Score = {s}',v
    log={key:int(val) for key,val in re.findall(r'(\w+)=(-?\d+)',a0.stderr.decode()) if key in cols}
    assert t==log['turns']
    w.writerow(dict(log,seed=seed,file=case.stem,input_sha=hashlib.sha256(x).hexdigest(),
      output_sha=hashlib.sha256(a0.stdout).hexdigest(),arm=arm.name,score=s,elapsed_ms=f'{ms:.3f}'))
   f.flush()
   if k%4==3:print(f'{a.result.name}: {k+1} cases',flush=True)
if __name__=='__main__':main()
