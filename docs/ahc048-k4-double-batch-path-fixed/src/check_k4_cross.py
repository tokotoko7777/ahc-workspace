#!/usr/bin/env python3
"""Check component legality, delivery, paint and exact same-recipe axes."""
import csv,hashlib,json,math,re,subprocess,sys
from collections import defaultdict
from decimal import Decimal
from pathlib import Path
from render_replay import replay_rgb
from replay import replay
out=Path(sys.argv[1]).resolve();out.mkdir()
(wd:=out/'visrun').mkdir()
(raw:=out/'raw').mkdir()
here=Path.cwd()
bench=here/'bin/k4_cross_fixture';coarse=here/'bin/tetra48_tape'
vis=here/'official/tools/target/release/vis'
def sh(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def run(cmd,inp=None,cwd=None):
    return subprocess.run(list(map(str,cmd)),input=inp,cwd=cwd,check=True,capture_output=True,timeout=15)
def take(t,i,keys):
    row=t[i]
    return [int(row[k]) for k in keys]
def independent(t,g,H,c_int,q,prefix):
    u=[0]*4;nonzero=wrapped=positives=call=0;dish=[]
    e=0.
    for i,row in enumerate(t):
        assert int(row['i'])==i
        mode,pk=('pure','w') if not prefix else ('freepure','fw')
        p=int(row[mode]);w=take(t,i,[f'{pk}{c}' for c in range(4)])
        assert all(0<=k<=q for k in w)
        if p>=0:
            assert sum(w)==0 and p<4
            z=c_int[p]
            n=0
            nonzero+=1
            r=tuple(q*(j-k) for j,k in zip(z,g[i]))
        else:
            assert sum(w)==q
            n=0
            for c,k in enumerate(w):
                if not k:continue
                positives+=1
                n+=int(k>q-u[c]%q)
                u[c]+=k
            wrapped+=n
            r=tuple(sum(w[c]*c_int[c][d] for c in range(4))-q*g[i][d] for d in range(3))
        val=sum(x*x for x in r)
        assert val==int(row['free2' if prefix else 'chosen2'])
        e+=math.sqrt(val)/(q*100000)
        dish.append(tuple((x+q*y)/(q*100000) for x,y in zip(r,g[i])))
        call=max(call,n+sum(k>0 for k in w))
    starts=sum((x+q-1)//q for x in u);end=sum(x//q for x in u)
    colors=sum(x>0 for x in u);chunks=positives+wrapped;le=starts*q-sum(u)
    top=dict(pours=starts+nonzero,ops=H+starts+nonzero+2*chunks-end+starts-colors,
             wraps=wrapped,left=le,mixed=H-nonzero,walls=2*chunks-end+starts-colors,
             positive=positives,chunks=chunks,opens=chunks,cuts=chunks-end,detaches=starts-colors,
             max_chunks_per_target=call)
    return top,e,dish
base_name=['coarse-single','coarse-double'];mode_names=base_name+['free19','free38']
stats=[]
for d in map(Path,sys.argv[2:]):
 for ix, meta in enumerate(csv.DictReader((d/'meta.csv').open())):
    case=d.name+'.'+meta['file']
    f=(d/'in'/(meta['file']+'.txt')).resolve()
    inp=f.read_bytes();lines=inp.decode().splitlines()
    assert sh(f)==meta['sha256']
    N,K,H,T,D=map(int,lines[0].split());assert N==20 and K==4 and H==1000
    conv=lambda z:tuple(int(Decimal(v)*100000) for v in z.split())
    c_int=[conv(z) for z in lines[1:5]]
    g=[conv(z) for z in lines[5:]]
    initial=raw/f'{case}.source.tsv'
    old=run([coarse,'diag',19,0,initial,ix],inp)
    current=[]
    for mode in mode_names:
        record=raw/f'{case}.{mode}.tsv';p=raw/f'{case}.{mode}.out'
        x=run([bench,mode,initial,record],inp);p.write_bytes(x.stdout)
        (raw/f'{case}.{mode}.err').write_bytes(x.stderr)
        z=run([vis,f,p],cwd=wd)
        (raw/f'{case}.{mode}.judge').write_bytes(z.stdout);assert not z.stderr
        get=lambda a:float(fields[a]) if a in ('error','full_error') else int(fields[a])
        fields=dict(k.split('=') for k in x.stderr.decode().split())
        assert fields['mode']==mode;expected_q=38 if mode=='free38' else 19;q=get('q');assert q==expected_q
        t=list(csv.DictReader(record.open(),delimiter='\t'))
        ps,e,colors=independent(t,g,H,c_int,q,False)
        free,e0,_=independent(t,g,H,c_int,q,True)
        for k,k2 in ps.items():assert k2==get(k),(case,mode,k,k2,get(k))
        assert len(t)==H and abs(e-get('error'))<5e-11 and abs(e0-get('full_error'))<5e-11
        for k in ('ops','wraps','pours'):assert free[k]==get(f'full_{k}')
        assert int(free['ops']>T)==get('full_over_cap')
        s,a=replay_rgb(inp,x.stdout);s2=replay(inp,x.stdout)
        score=int(re.fullmatch(rb'Score = (\d+)\s*',z.stdout)[1])
        assert score==s[0]==s2[0]==get('score')==1+D*(ps['pours']-H)+math.floor(10000*e+.5)
        assert get('full_cost')==1+D*(free['pours']-H)+math.floor(10000*e0+.5)
        assert s[1]==s2[1]==ps['pours'] and s[2]==s2[2]==ps['ops']<=T
        assert s[6]==s2[6]==0 and abs(s[7])<1e-7 and abs(s2[7])<1e-7 and abs(s[8]-float(ps['left'])/q)<1e-7
        assert abs(s2[8]-s[8])<1e-7 and abs(s[9]-e)<1e-8
        diff=max(abs(a-b) for x,y in zip(a,colors,strict=True) for a,b in zip(x,y,strict=True))
        assert diff<1e-9
        match=(not get('full_over_cap') and mode.startswith('free'))
        if match:assert abs(e-e0)<1e-10 and (ps==free)
        if mode in base_name:
            assert ps['wraps']==0
            old_fields=old.stdout.decode().strip().split('\t')
            assert len(old_fields)==30 and old_fields[0]=='diag' and int(old_fields[1])==19
            assert int(old_fields[12])==ps['pours'] and int(old_fields[14])==ps['ops'] and int(old_fields[25])==score
        u=dict(case=case,group=d.name,seed=meta['seed'],mode=mode,q=q,T=T,D=D,score=score,color_error=e,
             materials=D*(ps['pours']-H),max_component_diff=diff,left_g=s[8],full_error=e0,full_ops=free['ops'],
             full_wraps=free['wraps'],full_materials=D*(free['pours']-H),full_over_cap=get('full_over_cap'),
             full_cost=get('full_cost'),same_free_recipe=match,input_sha=sh(f),output_sha=sh(p),ledger_sha=sh(record),**ps)
        current.append(u)
    assert all(current[0][k]==current[1][k] for k in ('q','score','color_error','materials','ops','walls','pours','mixed','ledger_sha'))
    stats.extend(current)
    print(case,[(r['mode'],r['score'],r['mixed'],r['ops'],r['wraps']) for r in current],flush=True)
with (out/'scores.csv').open('w') as f:
    w=csv.DictWriter(f,stats[0].keys());w.writeheader();w.writerows(stats)
tab={}
for x in mode_names:
    rs=[r for r in stats if r['mode']==x]
    tab[x]={k:sum(r[k] for r in rs) for k in ('score','mixed','ops','walls','wraps','pours','materials','full_cost','full_over_cap')}
    tab[x].update(color_error=sum(r['color_error'] for r in rs),full_color_error=sum(r['full_error'] for r in rs),
        max_ops=max(r['ops'] for r in rs),max_chunks_per_target=max(r['max_chunks_per_target'] for r in rs),
        max_component_diff=max(r['max_component_diff'] for r in rs),full_feasible=sum(r['same_free_recipe'] for r in rs))
zs=dict(outputs=len(stats),modes=tab)
(out/'summary.json').write_text(json.dumps(zs,indent=2,sort_keys=True)+'\n')
print(json.dumps(zs,indent=2,sort_keys=True))
