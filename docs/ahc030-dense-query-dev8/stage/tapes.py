import argparse,csv,hashlib,math,re,subprocess
from pathlib import Path
class Judge:
 def __init__(self, data):
  t=iter(data.split());self.n=n=int(next(t));self.m=m=int(next(t));self.eps=float(next(t))
  self.dims=[]
  for _ in range(m):
   d=int(next(t));self.dims.append([(int(next(t)),int(next(t))) for _ in range(d)])
  shifts=[(int(next(t)),int(next(t))) for _ in range(m)];v=[0]*(n*n)
  for (dy,dx),shape in zip(shifts,self.dims):
   for y,x in shape:
    assert 0<=dy+y<n and 0<=dx+x<n
    v[(dy+y)*n+dx+x]+=1
  assert v==[int(next(t)) for _ in range(n*n)]
  self.noise=[float(next(t)) for _ in range(2*n*n)];assert next(t,None) is None
  self.oil=v;self.truth={i for i,x in enumerate(v) if x}
  self.spent=0.;self.time=0;self.dig=[];self.seen=set();self.solved=False
 def header(self):
  return f'{self.n} {self.m} {self.eps:.2f}\n'+''.join(str(len(s))+' '+' '.join(f'{y} {x}' for y,x in s)+'\n' for s in self.dims)
 def play(self,action):
  a=action.strip()
  if not a or a.startswith(b'#'):return
  assert not self.solved and self.time<2*self.n*self.n
  op,k,*c=a.split();k=int(k);c=list(map(int,c))
  assert 1<=k<=self.n*self.n and len(c)==2*k and all(0<=x<self.n for x in c)
  cells={y*self.n+x for y,x in zip(c[::2],c[1::2])};assert len(cells)==k
  if op==b'a':
   self.solved=cells==self.truth
   self.spent+=not self.solved
  elif op==b'q' and k==1:
   i=next(iter(cells));assert i not in self.seen;self.seen.add(i)
   self.dig.append((i,self.oil[i]))
   self.spent+=1.
  else:
   assert op==b'q' and k>=2
   self.spent+=1./math.sqrt(k)
   v=sum(self.oil[i] for i in cells)
   mu=(k-v)*self.eps+v*(1-self.eps)
   sd=math.sqrt(k*self.eps*(1-self.eps))
   assert max(0,math.floor(mu+sd*self.noise[self.time]+.5))>=0
  self.time+=1
 def score(self):
  return math.floor(1e6*max(self.spent,1./self.n)+.5) if self.solved else 10**9
 def public_digs(self):
  return self.header()+str(len(self.dig))+'\n'+''.join(f'{i} {r}\n' for i,r in self.dig)
def main():
 p=argparse.ArgumentParser()
 p.add_argument('directory',type=Path);p.add_argument('output',type=Path)
 p.add_argument('--tester',type=Path,default=Path('../ahc030_support_active_20261216/tools/tools/target/release/tester'))
 p.add_argument('--binary',type=Path,default=Path('bin/old-tape'))
 p.add_argument('--modes',nargs='+',default=['0','1'])
 a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
 with (a.output/'scores.tsv').open('w') as f:
  print('case\tseed\tmode\tscore\tdrills\tops\tpublic_sha256\tstdout_sha256',file=f,flush=True)
  for i,r in enumerate(csv.DictReader((a.directory/'meta.csv').open())):
   stem=r['file'];d=(a.directory/'in'/f'{stem}.txt').read_bytes()
   assert hashlib.sha256(d).hexdigest()==r['input_sha256']
   for mode in (a.modes if i%2==0 else reversed(a.modes)):
    cmd=[a.tester,a.binary] if mode=='strong' else [a.tester,a.binary,mode]
    z=subprocess.run(cmd,input=d,capture_output=True,check=True,timeout=4)
    j=Judge(d)
    for line in z.stdout.splitlines():j.play(line)
    assert j.solved and re.fullmatch(rb'Score = '+str(j.score()).encode()+rb'\s*',z.stderr),(r,mode,j.score(),z.stderr)
    tape=j.public_digs().encode()
    (a.output/f'{stem}.{mode}.pub').write_bytes(tape)
    (a.output/f'{stem}.{mode}.out').write_bytes(z.stdout)
    print(stem,r['seed'],mode,j.score(),len(j.dig),j.time,hashlib.sha256(tape).hexdigest(),hashlib.sha256(z.stdout).hexdigest(),sep='\t',file=f,flush=True)
if __name__=='__main__':main()
