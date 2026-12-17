#!/usr/bin/env python3
"""Fixed-work synthetic A/D/B smoke. No wall clocks or official datasets."""
import csv,hashlib,json,subprocess,sys
from pathlib import Path
from replay_bits import replay_bits
root,old,new,replayer,out=[Path(s).resolve() for s in sys.argv[1:6]]
out.mkdir(exist_ok=False)
sha=lambda x:hashlib.sha256(x).hexdigest()
def trace(raw):
    return next(x for x in raw.decode().splitlines() if x.startswith('TRACE048 '))
def arm_record(raw):
    matches=[x for x in raw.decode().splitlines() if x.startswith('K6PILOT ')]
    if not matches:return None
    assert len(matches)==1
    a=matches[0].split()[1:]
    assert len(a)%2==0
    return dict(zip(a[::2],a[1::2],strict=True))
def stable(z):
    lines=[]
    for l in z.decode().splitlines():
        v=l.split()
        if not v:continue
        if v[0]!='K6PILOT' and (len(v)-1)%2==0:
            pairs=[(a,b) for a,b in zip(v[1::2],v[2::2],strict=True) if not a.endswith('_us') and not a.startswith('us')]
            l=' '.join([v[0]]+[s for p in pairs for s in p])
        lines.append(l+'\n')
    return ''.join(lines)
def run(bin,mode,work,raw,name,pref=None):
    cmd=[bin,mode,str(work)]
    if pref is not None:cmd.append(pref)
    z=subprocess.run(cmd,input=raw,check=True,capture_output=True,timeout=8)
    (out/(name+'.out')).write_bytes(z.stdout)
    (out/(name+'.trace')).write_text(stable(z.stderr))
    return z.stdout,z.stderr
data=list(csv.DictReader((root/'fixtures.csv').open()))
assert len(data)==8
facts=[]
for i,case in enumerate(data):
    f=case['case'];p=root/(f+'.txt');raw=p.read_bytes()
    assert sha(raw)==case['sha256']
    ref,errA=run(old,'k5-portfolio',1,raw,f+'.A')
    d,errD=run(new,'k6-portfolio',1,raw,f+'.D',out/(f+'.D'))
    b,errB=run(new,'k6-shadow',1,raw,f+'.B',out/(f+'.B'))
    assert trace(errA)==trace(errD)==trace(errB)
    assert b==ref
    response=arm_record(errD)
    replay_old=replay_bits(raw,ref.decode())
    is_app=case['applicable']=='1'
    chosen=0;st=None;work=0;finish=0
    if is_app:
        shadow=arm_record(errB)
        assert response and shadow and response['arm']=='2' and shadow['arm']=='1'
        assert shadow['chosen']=='0' and shadow['actual']==shadow['old']==response['old']
        for k,x in response.items():
            if k not in ('arm','chosen','actual'):assert x==shadow[k],(f,k,x,shadow[k])
        assert response['ready']=='1' and response['done']=='1000' and response['spine']=='3' and response['stop']=='complete'
        assert int(response['old'])==replay_old[0]
        X=out/(f+'.D.k6.out');Z=out/(f+'.D.k6.dose')
        assert X.read_bytes()==(out/(f+'.B.k6.out')).read_bytes()
        assert Z.read_bytes()==(out/(f+'.B.k6.dose')).read_bytes()
        raw_draw=subprocess.run([replayer,p,X,Z],check=True,capture_output=True,text=True,timeout=4)
        deliveries,ops,pours,left=map(int,raw_draw.stdout.split())
        assert deliveries==1000 and ops==int(response['ops']) and pours==int(response['pours']) and left==30*(pours-1000)
        other=replay_bits(raw,X.read_text())
        assert other[:3]==(int(response['score']),pours,ops)
        assert other[6]==0 and abs(other[7])<1e-7 and abs(other[8]-left/30)<1e-7
        chosen=int(response['chosen'])
        assert chosen==(30 if int(response['score'])<replay_old[0] else 0)
        assert d==(X.read_bytes() if chosen==30 else ref)
        assert response['actual']==str(other[0] if chosen==30 else replay_old[0])
        st={'delivered':deliveries,'ops':ops,'pours':pours,'left_q_units':left,'wraps':int(response['wraps']),
            'ledger_fingerprint':response['hash'],'candidate_sha256':sha(X.read_bytes()),'dose_sha256':sha(Z.read_bytes()),
            'same_candidate_shadow':True,'synthetic_cost':other[0]}
        work=int(response['charge']);finish=int(response['shortcuts'])
        if f=='six-wrap':
            assert (ops,pours,left,int(response['wraps']))==(15669,1005,150,832)
        if f=='six-identical':
            assert finish==1000 and (ops,pours,left)==(2000,1000,0) and chosen==0
        if f=='six-line':assert finish==999
    else:
        assert response is None and arm_record(errB) is None and d==ref
        assert not (out/(f+'.D.k6.out')).exists() and not (out/(f+'.B.k6.dose')).exists()
    facts.append(dict(case=f,k=case['K'],t=case['T'],applicable=is_app,chosen_q=chosen,old_fixed_trace_equal=True,
        old_shadow_stdout_equal=True,chosen_stdout_sha256=sha(d),expected_draw=st,charged_units=work,pure_shortcuts=finish))
    print(f, 'K6-on' if is_app else 'untouched', 'choose', chosen, 'charge', work, flush=True)
# Explicit original render and K5 branches remain callable without adopting K6.
p=root/'outside-5.txt';raw=p.read_bytes()
A,e=run(old,'k5-portfolio',1,raw,'outside-5-original-A')
B,f=run(new,'k5-portfolio',1,raw,'outside-5-original-B')
assert A==B and trace(e)==trace(f)==trace(e) and arm_record(f) is None
p=root/'outside-8.txt';raw=p.read_bytes()
A,e=run(old,'render',1,raw,'outside-8-render-A')
B,f=run(new,'render',1,raw,'outside-8-render-B')
assert A==B and trace(e)==trace(f) and arm_record(f) is None
assert any(x['chosen_q']==30 for x in facts) and any(x['applicable'] and x['chosen_q']==0 for x in facts)
(out/'checks.json').write_text(json.dumps(dict(cases=facts,fixed_synthetic_outputs=28,exact_k6_draws=4,explicit_original=2),indent=2,sort_keys=True)+'\n')
