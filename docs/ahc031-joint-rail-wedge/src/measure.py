#!/usr/bin/env python3
import argparse,csv,hashlib,re,subprocess
from pathlib import Path
from benchmark import replay
R=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser()
p.add_argument('cohort',type=Path);p.add_argument('capture',type=Path);p.add_argument('dest',type=Path)
a=p.parse_args();a.dest.mkdir(parents=True)
H=lambda b:hashlib.sha256(b).hexdigest()
rows=[];window=[]
for r in csv.DictReader((a.capture/'capture.csv').open()):
    key=r['file'];f=(a.cohort/'in'/(key+'.txt')).resolve();old=(a.capture/(key+'.out')).resolve()
    b=f.read_bytes();assert H(b)==r['sha'] and H(old.read_bytes())==r['raw_sha']
    new=(a.dest/key).resolve()
    proc=subprocess.run([R/'build/wedge',f,old,new],check=True,capture_output=True,timeout=40)
    src=proc.stdout
    (a.dest/(key+'.log')).write_bytes(src)
    data=src.splitlines()
    assert data[0].startswith(b'INFO ') and data[-4].startswith(b'WIDTH ')
    allw,count,base,setup=map(int,data[0].split()[1:]);assert base==int(r['score'])
    width_us=int(data[-4].split()[1])
    for q in data[1:-4]:
        tag,*z=q.split();assert tag==b'WINDOW'
        w=dict(zip('policy axis start stop old_split widths area_initial gain area_gain changed_days width_delta dense_days'.split(),map(int,z),strict=True))
        window.append(r|w)
    proto=[]
    for row in data[-3:]:
        tag,*v=row.split();assert tag==b'ARM'
        w=dict(zip('policy new masks cells turns calls states dense_blocked cpu_us wall_us gain_sum chosen_area_gain changed_days width_delta'.split(),map(int,v),strict=True))
        name=new.with_suffix('.'+str(w['policy']));out=name.read_bytes()
        js=subprocess.run([R/'build/vis',f,name],cwd=a.dest,capture_output=True,check=True,timeout=8)
        j=re.search(rb'Score = (\d+)',js.stdout+js.stderr)
        truth=replay(b,out)
        assert j and int(j[1])==w['new']==truth['score']<=base
        for x,y in zip(('area','h','v'),('new_area','new_h','new_v')):
            w[y]=truth[x]
        assert w['chosen_area_gain']==int(r['area'])-truth['area']
        proto.append((truth['score'],w['states']))
        rows.append(r|dict(all_windows=allw,windows=count,setup_us=setup,width_shared_us=width_us)|w|dict(new_sha=H(out)))
    assert len({z[1]for z in proto})==1
    print(key,base,proto,allw,count,flush=True)
for name,table in [('measure',rows),('windows',window)]:
    if not table:continue
    with (a.dest/(name+'.csv')).open('w')as f:
        w=csv.DictWriter(f,fieldnames=list(table[0]),lineterminator='\n');w.writeheader();w.writerows(table)
