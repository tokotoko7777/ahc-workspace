#!/usr/bin/env python3
"""No-argument GNU C++23 submission smoke, only already used independent probes."""
from pathlib import Path
import hashlib,json,re,subprocess,sys,time
base=Path(__file__).resolve().parents[2];d=Path(__file__).resolve().parent
sys.path.insert(0,str(base/'src'))
from replay import replay
from replay_bits import replay_bits
a=[]
def sha(data):return hashlib.sha256(data).hexdigest()
b=d/'submission';assert b.is_file()
for label,K,T,tag,q in (('solo-00',4,12004,'K4DUAL',38),('solo-02',5,14005,'K5PILOT',38),
                         ('solo-04',6,16006,'K6PILOT',30)):
    f=base/'run/solo-gen'/label/'in/0000.txt';x=f.read_bytes()
    assert [int(v) for v in x.splitlines()[0].split()[:4]]==[20,K,1000,T]
    t=time.monotonic_ns()
    y=subprocess.run([b],input=x,capture_output=True,check=True,timeout=3.1)
    wall=(time.monotonic_ns()-t)/1e9
    w=d/(label+'.out');w.write_bytes(y.stdout); (d/(label+'.err')).write_bytes(y.stderr)
    j=subprocess.run([base/'bin/official-vis',f,w],cwd=d,capture_output=True,check=True,timeout=15)
    (d/(label+'.judge')).write_bytes(j.stdout)
    c=int(re.fullmatch(rb'Score = ([0-9]+)\s*',j.stdout)[1])
    rb=replay_bits(x,y.stdout); rf=replay(x,y.stdout)
    data=[line.split()[1:] for line in y.stderr.decode().splitlines() if line.startswith(tag+' ')]
    assert len(data)==1
    tr=dict(zip(data[0][::2],data[0][1::2],strict=True));choice=int(tr['chosen'])
    assert c==rb[0]==rf[0]>0 and rb[:3]==rf[:3] and 0<rb[2]<=T and wall<3.0
    assert int(tr['arm'])==(2 if K==6 else 3)
    if K==4:assert tr['applicable']=='1' and tr['q19_done']==tr['q38_done']=='1000' and choice in (19,38)
    if K==5:assert tr['n19']==tr['n38']=='1000' and choice in (19,38)
    if K==6:assert tr['done']=='1000' and tr['ready']=='1' and tr['actual']==str(c) and choice==q
    a.append(dict(probe=label,K=K,T=T,q=choice,score=c,ops=rb[2],wall=wall,
        in_sha=sha(x),out_sha=sha(y.stdout),err_sha=sha(y.stderr),judge_sha=sha(j.stdout)))
    print(label,'K',K,'q',choice,'score',c,'ops',rb[2],'wall',wall,flush=True)
(d/'smoke.json').write_text(json.dumps(dict(legal=3, no_cli_arguments=True,binary_sha=sha(b.read_bytes()),
  three_ways_legal=True, all_active_old_portfolio_preserved=True, cases=a),indent=2)+'\n')
