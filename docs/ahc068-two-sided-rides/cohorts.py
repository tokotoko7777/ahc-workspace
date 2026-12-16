from pathlib import Path
import hashlib,json,subprocess,sys
barriers=(25,65,102)
COUNTS={'dev':24,'iter':36,'repeat':36,'depth':24,'mutual':24,'rendezvous':36,'refine':32,'finaldev':36,'fixed':24,'holdout':48,'stress':24}
def sha(x):return hashlib.sha256(x).hexdigest()
def features(raw):
 x=raw.decode().split()
 assert int(x[0])==20 and len(x)==440
 cards=[int(z) for z in x[1:401]]
 walls=sum(z.count('1') for z in x[401:])
 row=sum(abs(i//20-c//20) for i,c in enumerate(cards));col=sum(abs(i%20-c%20) for i,c in enumerate(cards))
 return walls,row,col
def main(gen,prior,work,phase):
 d=work/phase;d.mkdir(parents=True,exist_ok=True)
 if phase=='official100':
  seeds=list(range(100));bands=0
 else:
  seeds=[int(sha(f'AHC068/space-time-swap/{phase}/1/{i}'.encode())[:15],16) for i in range(500)]
  assert not (set(seeds)&set(map(int,prior.read_text().split())))
  bands=4
 assert len(set(seeds))==len(seeds)
 rawseed=d/'all.seeds'
 rawseed.write_text(''.join(f'{x}\n' for x in seeds))
 if not (d/'input').exists():subprocess.run([gen,rawseed,'--dir',d/'input'],check=True,capture_output=True)
 result=[[] for _ in range(bands or 1)]
 for k,seed in enumerate(seeds):
  name=f'{k:04d}'; b=(d/'input'/(name+'.txt')).read_bytes()
  walls,row,col=features(b)
  bucket=sum(walls>t for t in barriers) if bands else 0
  if phase=='stress' and not (walls==0 or 28<=walls<=49 or 87<=walls<=102 or walls>=124):continue
  if bands and len(result[bucket])>=COUNTS[phase]//4:continue
  result[bucket].append(dict(file=name,seed=seed,input_sha=sha(b),walls=walls,bucket=bucket,row_md=row,col_md=col))
 if bands:assert all(len(g)==COUNTS[phase]//4 for g in result),(phase,[len(g) for g in result])
 rows=[e for t in zip(*result,strict=True) for e in t]
 (d/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':
 gen,prior,work=map(lambda x:Path(x).resolve(),sys.argv[1:4])
 main(gen,prior,work,sys.argv[4])
