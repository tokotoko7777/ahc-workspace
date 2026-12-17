import argparse,csv,hashlib,re,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('cohort',type=Path);p.add_argument('dest',type=Path)
a=p.parse_args();a.dest.mkdir(parents=True)
R=Path(__file__).resolve().parent.parent
rows=[]
for r in csv.DictReader((a.cohort/'manifest.csv').open()):
 k=r['file'];ins=a.cohort/'in'/(k+'.txt');b=ins.read_bytes()
 H=lambda z:hashlib.sha256(z).hexdigest()
 assert H(b)==r['sha']
 z=subprocess.run([R/'build/protected'],input=b,check=True,capture_output=True,timeout=6)
 out=a.dest/(k+'.out');out.write_bytes(z.stdout)
 v=subprocess.check_output([R/'build/vis',ins.resolve(),out.resolve()],cwd=a.dest)
 official=re.search(rb'^Score = (\d+)$',v,re.M)
 independent=subprocess.check_output([R/'build/score',ins,out]).split()
 assert official and int(official[1])==int(independent[0]) and int(independent[1])==0,(v,independent)
 rows.append(r|dict(score=int(independent[0]),sol_sha=H(z.stdout),source_sha=H((R/'src/protected.cpp').read_bytes())))
 print(k,int(independent[0]),flush=True)
with (a.dest/'captured.csv').open('w')as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
