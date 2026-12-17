#!/usr/bin/env python3
"""Private evaluation process: consumes frozen paths, replies, and official tools."""
import argparse,csv,hashlib,json,math,re,subprocess,time
from pathlib import Path
import numpy as np
from phase import Counts,Public,ent,field_bounds,get_counts,info,likelihood,mu,position_metrics,sha

def parse(data,public):
    lines=data.splitlines(keepends=True)
    intro=b''.join(lines[:1+public.m])
    a=list(map(int,b''.join(lines[1+public.m:1+2*public.m]).split()))
    assert len(a)==2*public.m
    targets=list(zip(a[::2],a[1::2],strict=True))
    tab=np.zeros(public.n**2,dtype=np.int16);indices=[]
    for p,xy,placed in zip(public.shift,targets,public.pos,strict=True):
        i=np.flatnonzero(np.all(p==xy,axis=1));assert len(i)==1
        indices.append(int(i[0]));tab[placed[i[0]]]+=1
    hidden=np.array(list(map(int,b''.join(lines[1+2*public.m:1+2*public.m+public.n]).split())),dtype=np.int16)
    assert np.array_equal(hidden,tab)
    eps=np.array(list(map(float,b''.join(lines[1+2*public.m+public.n:]).split())))
    assert len(eps)==2*public.n**2
    return intro,indices,hidden,eps

def response(k,e,v,z):
    return int(v) if k==1 else max(0,math.floor(mu(k,e,int(v))+math.sqrt(k*e*(1-e))*float(z)+.5))

def independent(n,e,tab,noise,actions,output):
    total=0.;ops=0;solved=False;drills=0;surveys=0;prefix=[]
    holes=set();truth={i for i,t in enumerate(tab) if t>0}
    checked=0;wanted=None
    for z in output.decode().splitlines():
        if not z:continue
        if z.startswith('#PREFIX'):
            p=list(map(int,z.split()[1:]))
            assert len(p)==2 and p==[len(prefix),wanted],(p,prefix,wanted)
            prefix.append(p[1]);continue
        assert wanted is None or len(prefix)==checked
        assert not solved and ops<2*n*n
        t,k,*loc=z.split();k=int(k)
        assert len(loc)==2*k and 1<=k<=n*n
        loc=list(map(int,loc));assert all(0<=p<n for p in loc)
        c=[r*n+s for r,s in zip(loc[::2],loc[1::2],strict=True)]
        assert len(set(c))==k
        if ops<len(actions):
            assert t=='q' and c==actions[ops]
            wanted=response(k,e,int(tab[c].sum()),noise[ops]);checked+=1
        assert t in {'q','a'}
        if t=='a':assert set(c)==truth;solved=True
        elif k==1:assert c[0] not in holes;holes.add(c[0]);drills+=1;total+=1.
        else:surveys+=1;total+=1/math.sqrt(k)
        ops+=1
    assert solved and len(prefix)==len(actions)
    return dict(score=math.floor(max(total,1/n)*1_000_000+.5),drills=drills,surveys=surveys,ops=ops,actual_replies=prefix,legal=True)

def physical(c,j,src,tab,noise,actions,binpath,tester,out):
    name=j['case']+'.'+j['arm']
    p=out/(name+'.plan')
    p.write_text(str(len(actions))+'\n'+''.join(str(len(a))+' '+' '.join(map(str,a))+'\n' for a in actions))
    z=subprocess.run([tester,binpath,p],input=src,capture_output=True,check=True,timeout=3)
    b=independent(c.n,c.e,tab,noise,actions,z.stdout)
    assert re.fullmatch(rb'Score = '+str(b['score']).encode()+rb'\s*',z.stderr),(name,z.stderr,b)
    (out/(name+'.out')).write_bytes(z.stdout);(out/(name+'.err')).write_bytes(z.stderr)
    b['action_sha256']=sha(z.stdout)
    return b

def diag(c,actions,truth,responses,z):
    if not actions:
        post=[np.full(len(p),1./len(p)) for p in c.pos]
        return dict(marginal_info_lb=0.,joint_info_ub=0.,noiseless_phase_info=0.,ceil_unique_positions=0.,conv_shape=[],compact_shifts=[],conv_adds=0,
            metrics=[position_metrics(post,truth) for _ in z],individual_y_info=[],evidence=[],phase_buckets={})
    sigs=get_counts(c,actions);ks=list(map(len,actions))
    out=Counts(sigs)
    # No private input until the conditioning below; all of these are functions
    # of the public distribution and the frozen queries.
    no=0.;cap=0.
    for v,_,weight in out.steps:
        no+=float(ent(weight));cap+=len(v)
    lb,per=field_bounds(sigs,ks,c.e)
    ub=info(out,ks,c.e)
    assert lb<=ub+2e-12
    xr=[];ys=[]
    for row in z:
        reply=[response(k,c.e,v,r) for k,v,r in zip(ks,responses,row,strict=True)]
        post,den=out.posterior(likelihood(out,ks,c.e,reply))
        xr.append(position_metrics(post,truth));ys.append([reply,den])
    backend={}
    if hasattr(out,'fast'):
        backend=dict(fft_layers=out.fast,direct_layers=out.direct,fallback_replies=out.fallback,
            max_clipped=float(out.max_clipped),fast_largest_grid=out.large_tmp)
    return dict(marginal_info_lb=lb,joint_info_ub=ub,noiseless_phase_info=no/math.log(2),backend=backend,
        ceil_unique_positions=cap/sum(map(len,c.pos)),conv_shape=list(out.mass.shape),compact_shifts=[len(v) for v,_,_ in out.steps],conv_adds=out.op,
        metrics=xr,individual_y_info=per,evidence=ys,
        phase_buckets=[len(v) for v,_,_ in out.steps])

def main():
    p=argparse.ArgumentParser()
    for n in ('cohort','plans','out','binary','tester'):p.add_argument(n,type=Path)
    a=p.parse_args();a.binary=a.binary.resolve();a.tester=a.tester.resolve()
    a.out.mkdir(parents=True,exist_ok=False)
    p=a.out/'dialogue';p.mkdir()
    with (a.out/'detail.jsonl').open('w') as pages:
        for row in csv.DictReader((a.cohort/'cases.csv').open()):
            case=row['file'];file=case+'.txt';body=(a.cohort/'in'/file).read_bytes();data=(a.cohort/'public'/file).read_bytes()
            assert sha(body)==row['input_sha256'] and sha(data)==row['public_sha256']
            x=json.loads((a.plans/(case+'.json')).read_text());c=Public(data)
            intro,truth,tab,noise=parse(body,c)
            assert data==intro
            seed=int.from_bytes(hashlib.sha256(f'phase-evaluation-replicas-v1/{row["seed"]}'.encode()).digest()[:8],'big')
            z=np.vstack([noise[:3],np.random.default_rng(seed).standard_normal((23,3))])
            costs=x['cost'];begin=time.process_time_ns()
            for stem,actions in [('off',[]),('dig',[[x['dig']]]),('other',[q['mask'] for q in x['other']]),('periodic',[q['mask'] for q in x['periodic']])]:
                nn=len(actions);ks=list(map(len,actions))
                expect=sum(1/math.sqrt(k) for k in ks)
                vals=[int(tab[q].sum()) for q in actions]
                d={'case':case,'arm':stem,'scope':row['stratum'],'meta':row,'cost':expect,'k':ks,'reps':len(z),'budget':costs}
                y=physical(c,d,body,tab,noise,actions,a.binary,a.tester,p)
                d.update(y)
                aux=diag(c,actions,truth,vals,z[:,:nn])
                assert (aux['evidence'][0][0] if nn else [])==y['actual_replies']
                d.update(aux)
                print(json.dumps(d,separators=(',',':')),file=pages,flush=True)
            used=(time.process_time_ns()-begin)/1e6
            print(case,c.m,c.n,round(used,2),flush=True)
if __name__=='__main__':main()
