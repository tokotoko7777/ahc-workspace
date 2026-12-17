#!/usr/bin/env python3
"""Audit a completed frozen wide gate outside the solver, using archived bytes only."""
import csv,hashlib,json,math,random,re,statistics,struct,collections,sys
from pathlib import Path
def h(x):return hashlib.sha256(x).hexdigest()
def read(x):return list(csv.DictReader(x.open()))
def j(x):return json.loads(x.read_text())
def score(x):return int(re.fullmatch(rb'Score = (\d+)\s*',x)[1])
def raw(d,key):
    return tuple((d/(key+'.'+ext)).read_bytes() for ext in ('out','err','judge'))
def main():
    d,p=map(Path,sys.argv[1:]);plan={z['file']:z for z in read(p)}
    assert len(plan)==96
    summary=j(d/'summary.json');assert summary['plan_sha']==h(p.read_bytes())
    fixed=read(d/'fixed_recipes.csv');pos=read(d/'positive.csv')
    off=j(d/'off_live.json');slow=j(d/'off_fixed.json');clock=j(d/'off_clock.json')
    counts=(len(fixed),len(pos),len(off),len(slow),len(clock))
    assert counts==(96,144,192,96,12)
    refs={}
    for r in fixed:
        s=r['file'];q=int(r['q'])
        assert r['input_sha']==plan[s]['sha256']
        a,b,c=raw(d/'fixed_recipes',s+'-q'+r['q'])
        assert (h(a),h(c))==(r['out_sha'],r['judge_sha']) and score(c)==int(r['official'])
        diag=json.loads(b);assert diag['pours']==int(r['pours']) and diag['score']==int(r['official'])
        refs[s,q]=(a,int(r['official']))
    by=collections.defaultdict(dict)
    for r in pos:
        s=r['file'];k=s+'-'+r['arm'];folder=d/'applicable'
        assert r['input_sha']==plan[s]['sha256']
        a,b=[(folder/(k+'.'+q)).read_bytes() for q in ('out','err')]
        assert (h(a),h(b))==(r['out_sha'],r['err_sha'])
        if r['status']=='ok':
            c=(folder/(k+'.judge')).read_bytes()
            assert h(c)==r['judge_sha'] and score(c)==int(r['cost'])
            if int(r['chosen']):assert a==refs[s,int(r['chosen'])][0]
            if r['arm'] in ('B','D') and all(0<int(r[q])<10**18 for q in ('q19','q38')):
                assert int(r['q19'])==refs[s,19][1] and int(r['q38'])==refs[s,38][1]
        by[s][r['arm']]=r
    pos_rec={}
    for c in ('natural-long','boundary','high-d','all'):
        bag=[r for s,r in by.items() if (c=='all' or plan[s]['cohort']==c)
                       and all(v['status']=='ok' for v in r.values())]
        a={}
        for b in 'AB':
            a_f=[int(v[b]['cost']) for v in bag];d_f=[int(v['D']['cost']) for v in bag]
            diff=[x-y for x,y in zip(a_f,d_f,strict=True)];ref=summary['positive']['eligible'][c][b]
            result=dict(n=len(diff),old=sum(a_f),new=sum(d_f),gain=sum(diff),max_excluded=sum(diff)-max(diff,default=0),
                        wtl=[sum(x>0 for x in diff),sum(x==0 for x in diff),sum(x<0 for x in diff)])
            assert all(result[k]==ref[k] for k in ('n','old','new','gain','max_excluded')) and result['wtl']==[ref[k] for k in ('wins','ties','losses')]
            a[b]=result
        pos_rec[c]=a
    off_by=collections.defaultdict(dict)
    dirs=d/'off'
    for r in off+slow+clock:
        q=r['file'];k=q+'-'+r['tag'];assert r['input_sha']==plan[q]['sha256']
        a=(dirs/(k+'.out')).read_bytes();b=(dirs/(k+'.err')).read_bytes()
        assert h(a)==r['output_sha'] and h(b)==r['err_sha']
        if r['status']=='ok':
            c=(dirs/(k+'.judge')).read_bytes()
            assert h(c)==r['judge_sha'] and score(c)==r['score'] and r['k5_seen']==0
        off_by[q][r['tag']]=r
    proof={x['file']:x for x in j(d/'off_proof.json')}
    tapes={};groups=collections.defaultdict(list);a_changed=[];d_changed=[]
    def eq(a,b):
        return (a['status']==b['status']=='ok' and
            all(a[k]==b[k] for k in ('output_sha','score','pours','ops','trace','k4_applicable','k4_chosen','k4_q19_done','k4_q38_done')) and
            a['k5_seen']==b['k5_seen']==0)
    for k,r in off_by.items():
        assert proof[k]['fixed_equal']==eq(r['FA'],r['FD'])
        if 'CA-write' in r:
            pend=dirs/(k+'.tape')
            t=pend.read_bytes() if pend.exists() else b''
            ts=[x[0] for x in struct.iter_unpack('@q',t)] if len(t)%8==0 else []
            a,b,c=[r[v] for v in ('CA-write','A-replay','D-replay')]
            same=(bool(ts) and ts==sorted(ts) and eq(a,b) and eq(a,c)
                and all(v['clocktrace'].get('positions')==v['clocktrace'].get('reads')==str(len(ts))
                        and v['clocktrace'].get('extra')=='0' and v['clocktrace'].get('anchors')=='0' for v in (a,b,c)))
            assert proof[k]['tape_sha']==h(t) and bool(proof[k]['clock_equal'])==same
            tapes[k]=dict(reads=len(ts),same=same)
        a,b,c,d=[r[t]['score'] for t in ('A1','A2','D1','D2')]
        if a!=b:a_changed.append([k,a,b])
        if c!=d:d_changed.append([k,c,d])
        if min(a,b,c,d)<=0:continue
        m=(math.log(c)+math.log(d)-math.log(a)-math.log(b))*0.5
        w=abs(math.log(c)-math.log(d))-abs(math.log(a)-math.log(b))
        t=math.log(max(c,d)/min(a,b))-math.log(max(a,b)/min(a,b))
        groups[r['A1']['cohort']].append((m,w,t))
    boot=None
    if sum(map(len,groups.values()))==48:
        seq=[groups[k] for k in sorted(groups)]
        assert len(seq)==4 and all(len(x)==12 for x in seq)
        boot=[]
        for col,q in enumerate(('logmean','logwidth')):
            rs=random.Random(660482019)
            trial=[sum(sum(rs.choice(s)[col] for _ in s)/len(s) for s in seq)/4 for _ in range(20000)]
            trial.sort();v=trial[18999]
            assert abs(v-summary['negative'][q]['upper95'])<1e-12
            boot.append(v)
        tail=max(r[2] for s in seq for r in s)
        assert abs(tail-summary['negative']['logtail'])<1e-12
    final=dict(all_rows=sum(counts),timed=len(pos)+len(off),position_bootstrap=boot,pos=pos_rec,
               clock=tapes,old_A_changes=a_changed,new_D_changes=d_changed,
               wide_gate_pass=summary['wide_gate_pass'],reconstruction=True)
    print(json.dumps(final,indent=2))
if __name__=='__main__':main()
