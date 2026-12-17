#!/usr/bin/env python3
from pathlib import Path
import hashlib,json,re,subprocess,sys
from replay import replay
from replay_bits import replay_bits
a=Path(sys.argv[1]).resolve()
f=Path(sys.argv[2]).resolve()
b=Path(sys.argv[3]).resolve()
b.mkdir(exist_ok=False)
v=Path('official/tools/target/release/vis').resolve()
raw=f.read_bytes()
rows=[]
for q,w in ((19,(3,3,4,4,5)),(38,(3,4,5,6,20))):
    cnt=[sum(i*k%q+k>q for i in range(1000)) for k in w]
    assert min(cnt)>0 and sum(w)==q
    p=subprocess.run([a,str(q),'2','0'],input=raw,capture_output=True,check=True)
    s=json.loads(p.stderr);assert s['wraps']==sum(cnt) and s['active_lanes']==10
    out=b/(f'q{q}.out');out.write_bytes(p.stdout)
    (b/(f'q{q}.err')).write_bytes(p.stderr)
    j=subprocess.run([v,f,out],cwd=b,capture_output=True,check=True)
    (b/(f'q{q}.judge')).write_bytes(j.stdout)
    official=int(re.fullmatch(rb'Score = (\d+)\s*',j.stdout)[1])
    sc=[r(raw,p.stdout) for r in (replay,replay_bits)]
    assert sc[0][:3]==sc[1][:3]==(official,s['pours'],s['ops']) and s['score']==official
    assert all(x[6]==0 and abs(x[7])<1e-7 and abs(x[8]-s['unused_stock_units']/q)<1e-7 for x in sc)
    rows.append(dict(q=q,weights=w,wrap_count_by_color=cnt,wraps=sum(cnt),official=official,ops=s['ops'],
                     pours=s['pours'],remaining=s['unused_stock_units']/q,compiled_separate=True,timing=False,
                     inp_sha=hashlib.sha256(raw).hexdigest(),out_sha=hashlib.sha256(p.stdout).hexdigest()))
z=json.dumps(rows,indent=2)+'\n'
(b/'stress.json').write_text(z)
print(z,end='')
