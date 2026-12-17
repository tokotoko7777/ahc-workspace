#!/usr/bin/env python3
"""Known-case one-shot K5 transfer pilot. Nothing opens the official 2,000."""
import argparse,collections,csv,hashlib,json,re,resource,subprocess,time
from pathlib import Path
from replay import replay
from replay_bits import replay_bits
F='f1f25b9f59813bc78071fe48b629aceb07a8697a348fa5619225602161173c6f'
P='deb17cb4dd902e1ba7965cdc24775c2c6796af1b972dc9baf1acc8064b362767'
V='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
OLD='dual-portfolio'
MODE={'A':OLD,'B':'k5-shadow','C':'k5-q19','D':'k5-portfolio'}
S=(1<<63)-1
def sha(b):return hashlib.sha256(b).hexdigest()
def getcpu():
    z=resource.getrusage(resource.RUSAGE_CHILDREN)
    return z.ru_utime+z.ru_stime
def trace(data,prefix):
    x,=[r.split()[1:] for r in data.decode().splitlines() if r.startswith(prefix+' ')]
    return {k:v if k=='stop' else int(v) for k,v in zip(x[::2],x[1::2],strict=True)}
def filelist(p):return list(csv.DictReader(p.open()))
def exact(vis,pin,po,raw,b,d):
    v=subprocess.run([vis,pin,po],cwd=d,capture_output=True,timeout=12)
    assert v.returncode==0
    (d/(po.stem+'.judge')).write_bytes(v.stdout)
    sc=int(re.fullmatch(rb'Score = (\d+)\s*',v.stdout)[1])
    a,c=replay(raw,b),replay_bits(raw,b)
    assert a[:3]==c[:3] and a[0]==c[0]==sc
    return sc,a[1],a[2],sha(v.stdout)
def smoke(binaries,vis,dir,inp,expected):
    raw=inp.read_bytes(); assert sha(raw)==expected
    _,k,h,t,_=map(int,raw.splitlines()[0].split());assert k==4 and t==12004 and h==1000
    z=[]
    for arm in 'AD':
        p=subprocess.run([binaries[arm],MODE[arm],'30'],input=raw,capture_output=True,check=True,timeout=12)
        ref=trace(p.stderr,'TRACE048')
        assert ref['fixed']==30 and not any(x.startswith(b'K5PILOT ') for x in p.stderr.splitlines())
        out=dir/f'off-k4-{arm}.out';out.write_bytes(p.stdout)
        (dir/f'off-k4-{arm}.err').write_bytes(p.stderr)
        sc,po,op,hx=exact(vis,inp,out,raw,p.stdout,dir)
        z.append((p.stdout,ref,sc,po,op))
    assert z[0]==z[1]
    return dict(outsha=sha(z[0][0]),inputsha=expected,score=z[0][2],trace=z[0][1],same=True,arm_A_D=True,fixed=30,K=4,T=12004)
FIELDS=('file seed input_sha T D arm order status wall cpu cost legal_official pours ops judge_sha out_sha err_sha '
 'old_score old_warm old_called old_complete old_stop old_hash old_candidate '
 'q19 q38 n19 n38 w19 w38 ops19 ops38 pours19 pours38 wraps19 wraps38 us19 us38 build_us chosen').split()
def one(binaries,vis,dir,meta,p,arm,order,qref):
    f=meta['file'];key=f+'-'+arm;raw=p.read_bytes();assert sha(raw)==meta['sha256']
    _, k, h, T, D=map(int,raw.splitlines()[0].split());assert (k,h,T,D)==(5,1000,int(meta['T']),int(meta['D'])) and T>=14005
    row={u:'' for u in FIELDS};row.update(file=f,seed=meta['seed'],input_sha=meta['sha256'],T=T,D=D,arm=arm,order=order,status='ok')
    u0=getcpu();w0=time.monotonic_ns()
    try: x=subprocess.run([binaries[arm],MODE[arm],'0'],input=raw,capture_output=True,timeout=3.2)
    except subprocess.TimeoutExpired as ex:
        row['status']='timeout';x=ex
    wall=(time.monotonic_ns()-w0)/1e9;cpu=getcpu()-u0
    if row['status']=='ok' and x.returncode!=0:row['status']='exit'
    a,b=x.stdout or b'',x.stderr or b''
    row.update(wall=f'{wall:.9f}',cpu=f'{cpu:.9f}',out_sha=sha(a),err_sha=sha(b))
    out=dir/(key+'.out');out.write_bytes(a)
    (dir/(key+'.err')).write_bytes(b)
    if row['status']!='ok':return row
    try:
        sc,po,op,j=exact(vis,p,out,raw,a,dir)
        tr=trace(b,'TRACE048');frozen=trace(b,'K4DUAL')
        assert tr['fixed']==0 and frozen['applicable']==frozen['build_us']==frozen['chosen']==0
        row.update(cost=sc,legal_official=1,pours=po,ops=op,judge_sha=j,old_score=frozen['old'],
                   old_warm=tr['warmed'],old_called=tr['called'],old_complete=tr['completed'],
                   old_stop=tr['stop'],old_hash=tr['integer_hash'],old_candidate=tr['candidate_hash'])
        if arm=='A':
            assert b'K5PILOT ' not in b and frozen['old']==sc
            row['chosen']=0
        else:
            tn=trace(b,'K5PILOT');assert tn['arm']=='.BCD'.index(arm) and tn['old']==frozen['old']
            for c in ('q19','q38','n19','n38','w19','w38','ops19','ops38','pours19','pours38','wraps19','wraps38','us19','us38','build_us','chosen'):
                row[c]=tn[c]
            for q in (19,38):
                if tn['q'+str(q)]<S:
                    ref=qref[(meta['file'],q)]
                    assert tn['n'+str(q)]==1000 and tn['q'+str(q)]==int(ref['official'])
                    assert tn['ops'+str(q)]==int(ref['ops']) and tn['pours'+str(q)]==int(ref['pours'])
                else:assert 0<=tn['n'+str(q)]<=1000
            score=(frozen['old'] if arm=='B' else min(frozen['old'],tn['q19']) if arm=='C'
                    else min(frozen['old'],tn['q19'],tn['q38']))
            q=0 if score==frozen['old'] else 19 if score==tn['q19'] else 38
            assert score==sc==tn['actual'] and q==tn['chosen']
            if q:assert po==tn['pours'+str(q)] and op==tn['ops'+str(q)]<=14005
        if wall>=3:row['status']='wall-over'
    except Exception as e:
        row['status']='validator'
        (dir/(key+'.failed')).write_text(repr(e)+'\n')
    return row
def main():
    p=argparse.ArgumentParser()
    p.add_argument('cohort',type=Path)
    p.add_argument('geometry_scores',type=Path)
    p.add_argument('solo',type=Path)
    p.add_argument('output',type=Path)
    z=p.parse_args()
    cohort=z.cohort.resolve();d=z.output.resolve();d.mkdir()
    vis=Path('official/tools/target/release/vis').resolve()
    frozen=Path('bin/k4_dual').resolve();pilot=Path('bin/k5_live_pilot').resolve()
    assert sha(frozen.read_bytes())==F and sha(pilot.read_bytes())==P and sha(vis.read_bytes())==V
    bins=dict(A=frozen,B=pilot,C=pilot,D=pilot)
    hold=filelist(z.solo)[0];assert hold['file']=='solo-00'
    off=smoke(bins,vis,d,Path(hold['input_path']),hold['input_sha'])
    (d/'k4-fixed-check.json').write_text(json.dumps(off,indent=2)+'\n')
    ref={(r['case'],int(r['q'])):r for r in filelist(z.geometry_scores) if r['mode']=='1'}
    rows=filelist(cohort/'meta.csv');assert len(rows)==3 and len(ref)==6
    all=[]
    with (d/'scores.csv').open('w') as ledger:
        s=csv.DictWriter(ledger,fieldnames=FIELDS)
        s.writeheader()
        for a,permutation in zip(rows,['ABCD','CDAB','BADC'],strict=True):
            for k,arm in enumerate(permutation):
                r=one(bins,vis,d,a,cohort/'in'/(a['file']+'.txt'),arm,k,ref)
                all.append(r);s.writerow(r);ledger.flush()
                print(a['file'],arm,r['status'],r['cost'],r['wall'],r['old_complete'],r['chosen'],flush=True)
    assert len(all)==12
    good=all and sum(x['status']=='ok' for x in all)==len(all)
    same=[]
    bouts=[]
    for a in rows:
        ar={r['arm']:r for r in all if r['file']==a['file']}
        g=[ar[c] for c in 'BCD']
        eq=all_equal([tuple(t[k] for k in ('q19','q38','n19','n38','w19','w38','ops19','ops38','pours19','pours38','wraps19','wraps38')) for t in g])
        all_finished=all_true(t['n19']==t['n38']==1000 and t['q19']!=S and t['q38']!=S for t in g)
        same.append(dict(file=a['file'],same_plan=eq,all_complete=all_finished))
        if all_true(t['status']=='ok' for t in ar.values()):
            row={'file':a['file'],'A':ar['A']['cost'],'B':ar['B']['cost'],'C':ar['C']['cost'],'D':ar['D']['cost']}
            for c in 'ABCD':
                row[c+'_iteration']=ar[c]['old_complete']
                row[c+'_old']=ar[c]['old_score']
            for c in 'BCD':
                row[c+'_q19']=ar[c]['q19'];row[c+'_q38']=ar[c]['q38'];row[c+'_build_us']=ar[c]['build_us']
            bouts.append(row)
    maxwall=max(float(r['wall']) for r in all)
    yes=good and maxwall<=2.60 and all_true(x['same_plan'] and x['all_complete'] for x in same) and len(bouts)==3 and all_true(r['D']<min(r['A'],r['B']) for r in bouts)
    data=dict(pilot_pass=yes,valid=sum(x['status']=='ok' for x in all),n=len(all),maxwall=maxwall,k4_exact=off,same_compute=same,results=bouts)
    print(json.dumps(data,indent=2))
    (d/'summary.json').write_text(json.dumps(data,indent=2)+'\n')
def all_true(xs):return all(xs)
def all_equal(xs):return all(x==xs[0] for x in xs)
if __name__=='__main__':main()
