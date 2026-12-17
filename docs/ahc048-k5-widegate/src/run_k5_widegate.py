#!/usr/bin/env python3
"""One-shot preregistered wide gate. Never execute a genuine evaluation."""
from pathlib import Path
import argparse,collections,csv,hashlib,json,math,os,random,re,statistics,struct,subprocess,time
from run_k5_live_pilot import one,exact,trace,sha,F,P,V,FIELDS,MODE

CLOCK_A='09ab667db4957ac1fbbf0ac1a60242a890ee7d2053650b06b722f001dd71ad9d'
CLOCK_D='3f8bf08c071216f483ac76e1f1b198f27cb56a1885a0d6a8f81b3f353b6f6c62'
def csv_read(p):return list(csv.DictReader(p.open()))
def dump(p,x):p.write_text(json.dumps(x,indent=2,sort_keys=True)+'\n')
def write_csv(p,rows,fields=None):
    with p.open('w') as f:
        t=csv.DictWriter(f,fieldnames=fields or rows[0].keys());t.writeheader();t.writerows(rows)
def checked(path,h):
    q=Path(path).resolve();assert sha(q.read_bytes())==h;return q
def check_input(x):
    p=Path(x['input_path']).resolve(); raw=p.read_bytes()
    assert sha(raw)==x['sha256']
    N,K,H,T,D=map(int,raw.splitlines()[0].split())
    assert (N,K,H,T,D)==(20,int(x['K']),1000,int(x['T']),int(x['D']))
    assert bool(int(x['eligible']))==(K==5 and T>=14005)
    return p,raw
def fixed_q(d,vis,solver,rows):
    dst=d/'fixed_recipes';dst.mkdir()
    data={}
    for x in rows:
        p,raw=check_input(x)
        for q in (19,38):
            tag=f"{x['file']}-q{q}"
            z=subprocess.run([solver,str(q),'1','0'],input=raw,capture_output=True,check=True,timeout=15.)
            out=dst/(tag+'.out');out.write_bytes(z.stdout);(dst/(tag+'.err')).write_bytes(z.stderr)
            r=json.loads(z.stderr)
            sc,n,ops,j=exact(vis,p,out,raw,z.stdout,dst)
            assert sc==r['score'] and n==r['pours'] and ops==r['ops']<=min(14005,int(x['T']))
            data[(x['file'],q)]=dict(file=x['file'],seed=x['seed'],input_sha=x['sha256'],
                                    **r,official=sc,out_sha=sha(z.stdout),judge_sha=j)
    assert len(data)==96
    write_csv(d/'fixed_recipes.csv',list(data.values()))
    return data
def poslive(d,bins,vis,rows,qref):
    pdir=d/'applicable';pdir.mkdir()
    tab=[]
    with (d/'positive.csv').open('w') as h:
        w=csv.DictWriter(h,FIELDS);w.writeheader()
        for x in rows:
            pin,_=check_input(x)
            for i,c in enumerate(x['live_order']):
                r=one(bins,vis,pdir,x,pin,c,i,qref)
                if r['status']=='ok' and r['chosen']:
                    q=int(r['chosen']);ref=d/'fixed_recipes'/f"{x['file']}-q{q}.out"
                    if (pdir/f"{x['file']}-{c}.out").read_bytes()!=ref.read_bytes():
                        r['status']='fixed-output-mismatch'
                w.writerow(r);h.flush();tab.append(r)
                print('pos',x['file'],c,r['status'],r['cost'],r['wall'],flush=True)
    assert len(tab)==144
    return tab
def off(d,x,tag,label,binary,vis,work=0,clock=None,path=None,max_seconds=3.2):
    pin,raw=check_input(x)
    key=f"{x['file']}-{tag}"
    env=dict(os.environ)
    for e in ('AHC_CLOCK_POLICY_CAP','AHC_CLOCK_RECORD','AHC_CLOCK_REPLAY'):env.pop(e,None)
    if clock:env['AHC_CLOCK_'+clock]=str(path)
    out=d/(key+'.out')
    start=time.monotonic_ns()
    try:
        p=subprocess.run([binary,MODE[label],str(work)],input=raw,capture_output=True,timeout=max_seconds,env=env)
        status='ok' if p.returncode==0 else 'exit'
    except subprocess.TimeoutExpired as p:status='timeout';exe=p
    else:exe=p
    wall=(time.monotonic_ns()-start)/1e9
    b,e=exe.stdout or b'',exe.stderr or b''
    out.write_bytes(b);(d/(key+'.err')).write_bytes(e)
    r=dict(file=x['file'],cohort=x['cohort'],seed=x['seed'],T=x['T'],K=x['K'],tag=tag,work=work,clock=clock or '',
           input_sha=x['sha256'],output_sha=sha(b),err_sha=sha(e),status=status,wall=wall,
           score=0,pours=0,ops=0,judge_sha='',k4_applicable=-1,k4_q19_done=-1,k4_q38_done=-1,k4_chosen=-1,
           k5_seen=-1,trace=dict(),clocktrace=dict())
    if status!='ok':return r
    try:
        z=trace(e,'K4DUAL'); t=trace(e,'TRACE048')
        sc,n,ops,j=exact(vis,pin,out,raw,b,d)
        active=int(int(x['K'])==4 and int(x['T'])>=12004)
        seen=int(any(l.startswith(b'K5PILOT ') for l in e.splitlines()))
        assert not seen and int(z['applicable'])==active and int(t['fixed'])==work
        assert min(z['old'],z['q19'],z['q38'])==sc
        assert int(z['chosen']) in (0,19,38)
        if not active:assert z['q19_done']==z['q38_done']==z['chosen']==z['build_us']==0
        if clock:
            s,=[l.split()[1:] for l in e.decode().splitlines() if l.startswith('CLOCKCHECK ')]
            r['clocktrace']=dict(zip(s[::2],s[1::2],strict=True))
        r.update(score=sc,pours=n,ops=ops,judge_sha=j,trace=t,k4_applicable=active,k4_chosen=z['chosen'],
                 k4_q19_done=z['q19_done'],k4_q38_done=z['q38_done'],k5_seen=seen)
        if not clock and not work and wall>=3:r['status']='wall-over'
    except Exception as err:
        r['status']='validator';(d/(key+'.failed')).write_text(repr(err)+'\n')
    return r
def same(a,b):
    return (a['status']==b['status']=='ok'
            and all(a[k]==b[k] for k in ('output_sha','score','pours','ops','trace','k4_applicable','k4_chosen','k4_q19_done','k4_q38_done'))
            and a['k5_seen']==b['k5_seen']==0)
def offtests(d,bins,clocks,vis,rows):
    folder=d/'off';folder.mkdir()
    all_live=[];fixed=[];clocked=[];proof=[]
    for x in rows:
        fixedA=off(folder,x,'FA','A',bins['A'],vis,30,max_seconds=12)
        fixedD=off(folder,x,'FD','D',bins['D'],vis,30,max_seconds=12)
        fixed += [fixedA,fixedD]
        proof.append(dict(file=x['file'],fixed_equal=same(fixedA,fixedD),clock_equal=None))
        assert len(x['live_order'].split())==4
        for tag in x['live_order'].split():
            z=off(folder,x,tag,tag[0],bins[tag[0]],vis)
            all_live.append(z);print('off-live',x['file'],tag,z['status'],z['score'],z['wall'],flush=True)
    for x in (v for v in rows if int(v['clock_replay'])):
        key=x['file'];tape=folder/(key+'.tape')
        a=off(folder,x,'CA-write','A',clocks[0],vis,clock='RECORD',path=tape,max_seconds=12)
        b=off(folder,x,'A-replay','A',clocks[0],vis,clock='REPLAY',path=tape,max_seconds=12)
        c=off(folder,x,'D-replay','D',clocks[1],vis,clock='REPLAY',path=tape,max_seconds=12)
        t=tape.read_bytes() if tape.exists() else b''
        ts=[j[0] for j in struct.iter_unpack('@q',t)] if len(t)%8==0 else []
        ctrl=(bool(ts) and ts==sorted(ts) and same(a,b) and same(a,c)
              and all(x['clocktrace'].get('reads')==x['clocktrace'].get('positions')==str(len(ts))
                      and x['clocktrace'].get('anchors')=='0' and x['clocktrace'].get('extra')=='0' for x in (a,b,c)))
        item,=[u for u in proof if u['file']==key]
        item.update(clock_equal=ctrl,clock_positions=len(ts),tape_sha=sha(t))
        clocked.extend([a,b,c]);print('clock',key,ctrl,len(ts),flush=True)
    for n,o in [('off_live.json',all_live),('off_fixed.json',fixed),('off_clock.json',clocked),('off_proof.json',proof)]:dump(d/n,o)
    assert len(all_live)==192 and len(fixed)==96 and len(clocked)==12
    return all_live,proof
def stat(groups,key):
    rng=random.Random(660482019)
    t=[]
    for _ in range(20000):
        z=sum(statistics.mean(rng.choice(r)[key] for i in range(len(r))) for r in groups)/len(groups)
        t.append(z)
    t.sort()
    return {'mean':sum(statistics.mean(x[key] for x in r) for r in groups)/len(groups),
            'upper95':t[math.ceil(.95*len(t))-1]}
def guard(live,proof,d):
    by=collections.defaultdict(dict)
    for r in live:by[r['file']][r['tag']]=r
    fixed=all(r['fixed_equal'] for r in proof)
    clk=all(r['clock_equal'] for r in proof if r['clock_equal'] is not None) and sum(r['clock_equal'] is not None for r in proof)==4
    valid=all(r['score']>0 and r['status']=='ok' and r['k5_seen']==0 for r in live)
    mx=max(r['wall'] for r in live)
    diffs=[]
    for i,b in by.items():
        if not all(r['score']>0 for r in b.values()):continue
        a=[b[t]['score'] for t in ('A1','A2')];c=[b[t]['score'] for t in ('D1','D2')]
        u=lambda x: math.log(x)
        diffs.append(dict(file=i,cohort=b['A1']['cohort'],A1=a[0],A2=a[1],D1=c[0],D2=c[1],
                          delta=sum(map(u,c))/2-sum(map(u,a))/2,
                          width=abs(u(c[0])-u(c[1]))-abs(u(a[0])-u(a[1])),
                          tail=u(max(c)/min(a))-u(max(a)/min(a)),A_repeat=a[1]-a[0],
                          D_repeat=c[1]-c[0],A_byte_eq=b['A1']['output_sha']==b['A2']['output_sha'],
                          D_byte_eq=b['D1']['output_sha']==b['D2']['output_sha']))
    if diffs:write_csv(d/'off_diffs.csv',diffs)
    result=dict(valid=valid,fixed=fixed,clock=bool(clk),maxwall=mx,comparison_cases=len(diffs),pass_gate=False)
    if len(diffs)!=48:return result
    gr=collections.defaultdict(list)
    for r in diffs:gr[r['cohort']].append(r)
    assert len(gr)==4 and all(len(r)==12 for r in gr.values())
    g=[gr[q] for q in sorted(gr)]
    m=stat(g,'delta');w=stat(g,'width');ta=max(z['tail'] for z in diffs)
    result.update(logmean=m,logwidth=w,logtail=ta,
                  pass_gate=bool(valid and fixed and clk and mx<=2.60 and m['upper95']<=math.log1p(.002)
                      and w['upper95']<=math.log1p(.002) and ta<=math.log1p(.02)))
    return result
def positive(z,ref,plan,d):
    by=collections.defaultdict(dict)
    for r in z:by[r['file']][r['arm']]=r
    rlog=[]
    assert len(by)==48
    cohorts={x['file']:x['cohort'] for x in plan}
    for k,g in by.items():
        if any(g[a]['status']!='ok' for a in ('A','B','D')):continue
        a,b,c=[g[t] for t in ('A','B','D')]
        eq=all(b[t]==c[t] for t in ('q19','q38','n19','n38','w19','w38','ops19','ops38','pours19','pours38','wraps19','wraps38'))
        complete=all(t['n19']==t['n38']==1000 and 0<t['q19']<10**18 and 0<t['q38']<10**18 for t in (b,c))
        assert b['q19']==int(ref[(k,19)]['official']) or not complete
        rlog.append(dict(file=k,cohort=cohorts[k],A=a['cost'],B=b['cost'],D=c['cost'],D_chosen=c['chosen'],
                         q19=ref[(k,19)]['official'],q38=ref[(k,38)]['official'],ops19=ref[(k,19)]['ops'],ops38=ref[(k,38)]['ops'],
                         pours19=ref[(k,19)]['pours'],pours38=ref[(k,38)]['pours'],
                         A_done=a['old_complete'],B_done=b['old_complete'],D_done=c['old_complete'],
                         A_old=a['old_score'],B_old=b['old_score'],D_old=c['old_score'],
                         B_build_us=b['build_us'],D_build_us=c['build_us'],same=eq,complete=complete))
    if rlog:write_csv(d/'positive_compare.csv',rlog)
    bycol={}
    for gr in ('natural-long','boundary','high-d','all'):
        t=[r for r in rlog if gr=='all' or r['cohort']==gr]
        z0={}
        for c in 'AB':
            v=[r[c]-r['D'] for r in t]
            z0[c]=dict(n=len(v),old=sum(r[c] for r in t),new=sum(r['D'] for r in t),gain=sum(v),
                       min=min(v,default=0),max_excluded=sum(v)-max(v,default=0),
                       wins=sum(x>0 for x in v),ties=sum(x==0 for x in v),losses=sum(x<0 for x in v))
        bycol[gr]=z0
    mx=max(float(r['wall']) for r in z)
    ready=len(rlog)==48 and all(r['same'] and r['complete'] for r in rlog)
    check=all(v['min']>=0 and v['gain']>0 and v['max_excluded']>0 for g in bycol.values() for v in g.values())
    return dict(valid=sum(r['status']=='ok' for r in z),maxwall=mx,eligible=bycol,matching=ready,
                q38_selected=sum(r['D_chosen']==38 for r in rlog),
                q19_selected=sum(r['D_chosen']==19 for r in rlog),
                only_q19_official=sum(x['q19'] for x in rlog),only_q38_official=sum(x['q38'] for x in rlog),
                pass_gate=ready and check and mx<=2.60)
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('plan',type=Path);ap.add_argument('output',type=Path)
    a=ap.parse_args()
    assert os.sched_getaffinity(0)=={6}
    freeze=a.plan.resolve()
    rows=csv_read(freeze);d=a.output.resolve();d.mkdir()
    assert len(rows)==len({r['seed'] for r in rows})==len({r['sha256'] for r in rows})==96
    pos=[r for r in rows if int(r['eligible'])];neg=[r for r in rows if not int(r['eligible'])]
    assert len(pos)==48 and len(neg)==48 and all(check_input(r) for r in rows)
    abc=checked('bin/k4_dual',F);new=checked('bin/k5_live_pilot',P)
    cl=(checked('bin/k4_dual-smallind-clock',CLOCK_A),checked('bin/k5_live_pilot-smallind-clock',CLOCK_D))
    bins={'A':abc,'B':new,'D':new}
    vis=checked('official/tools/target/release/vis',V)
    q=Path('bin/k5_plane_draw').resolve()
    qref=fixed_q(d,vis,q,pos)
    tbl=poslive(d,bins,vis,pos,qref)
    outside,proof=offtests(d,bins,cl,vis,neg)
    x=positive(tbl,qref,pos,d);y=guard(outside,proof,d)
    result=dict(positive=x,negative=y,wide_gate_pass=x['pass_gate'] and y['pass_gate'],n_validation=len(rows),
                no_official_2000=True,no_submit=True,formal_needs_parent_audit=True,plan_sha=sha(freeze.read_bytes()))
    dump(d/'summary.json',result)
    print(json.dumps(result,indent=2),flush=True)
if __name__=='__main__':main()
