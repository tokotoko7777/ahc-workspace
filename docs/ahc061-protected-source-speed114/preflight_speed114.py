from pathlib import Path
import subprocess,random,re,hashlib,os,sys,json
B=Path('.');sys.path.insert(0,str(B/'tools'))
from replay import replay
X=(B/'artificial-preflight88.txt').read_bytes()
R={}
for n in range(4):
 f=B/'build'/f'speed114-{n}'
 args=[6,44,10,8,1700,197512143]
 a=subprocess.run([B/'official/target/release/tester',f,*map(str,args)],input=X,capture_output=True,check=True,timeout=2,
                  env={**os.environ,'AHC061_TRACE':'1'}).stderr
 z=lambda k:[q.split()for q in re.findall(rb'^'+k+rb' (.+)$',a,re.M)]
 assert list(map(int,z(b'Config88')[0]))==args+[45]
 assert z(b'Mode114')==[[str(n).encode()]] and z(b'First114')==[[b'2660',b'0']]
 q=[list(map(int,g))for g in z(b'Turn')];score=replay(X,q)
 assert z(b'Score =')==z(b'Raw score =')==[[str(score).encode()]]
 tele=list(map(int,z(b'Telemetry')[0]));assert tele[3]==0
 R[n]={'turn_digest':hashlib.sha256(repr(q).encode()).hexdigest(),'telemetry':tele,'raw':score,
      'binary_sha':hashlib.sha256(f.read_bytes()).hexdigest(),'solver_cpu':float(z(b'Self114')[0][0])}
 print(n,R[n],flush=True)
for key in ('turn_digest','telemetry','raw'):
 assert len({str(v[key])for v in R.values()})==1
(B/'speed114-preflight.json').write_text(json.dumps(R,indent=2)+'\n')
