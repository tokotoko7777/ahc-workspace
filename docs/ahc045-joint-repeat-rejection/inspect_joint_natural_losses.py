#!/usr/bin/env python3
import argparse,fcntl,gzip,hashlib,json,os,re,subprocess
from pathlib import Path
from compare_locked import connect,mst,weights
from matching_tape import tape
sha=lambda b:hashlib.sha256(b).hexdigest()
PHASE=('early','boundary','small','adapt','late','end','reserve','mandatory','passive','far_queries','packed_far',
 'near_q','near_solved','near_changes','direct','catalog','scored','windows','refuted','changed','prepared',
 'priced','tree_us','core_q','core_changes')
def actual(raw:bytes,tree:bytes,log:bytes,meta:dict):
    sizes,d=weights(raw)
    n,m,Q,L,W=map(int,raw.splitlines()[0].split())
    q,g,T=tape(sizes,tree)
    G={u:i for i,c in enumerate(g) for u in c}
    hit=set();in_group=set()
    local_windows=0
    for x in q:
        ans=set(mst(x,d));hit|=ans
        if len({G[u] for u in x})==1:in_group|=ans;local_windows+=1
    x={'score':0,'memb_bound':0,'tr_tree_regret':0,'large_best':0,'large_output':0,
       'large_true_MST_edges':0,'large_true_MST_edges_seen':0,'large_true_MST_edges_seen_unmixed':0,
       'large_true_MST_edges_seen_used':0,'large_true_MST_edges_unseen_used':0,'small_output':0,
       'within_group_queries':local_windows,'L':L,'W':W,'M':m}
    for c,tree in zip(g,T):
        r=set(mst(c,d));t={tuple(sorted(e)) for e in tree}
        z=sum(d(*e) for e in r);a=sum(d(*e) for e in t)
        x['score']+=a;x['memb_bound']+=z;x['tr_tree_regret']+=a-z
        if len(c)<=L:x['small_output']+=a;continue
        x['large_best']+=z;x['large_output']+=a;x['large_true_MST_edges']+=len(r)
        x['large_true_MST_edges_seen']+=len(r&hit);x['large_true_MST_edges_seen_unmixed']+=len(r&in_group)
        x['large_true_MST_edges_seen_used']+=len(r&hit&t);x['large_true_MST_edges_unseen_used']+=len((r&t)-hit)
    assert x['memb_bound']+x['tr_tree_regret']==x['score']==meta['score']
    assert len(meta['qflow'])==len(PHASE)
    fit=re.search(rb'^LATENT (.+)$',log,re.M);multi=re.search(rb'^MULTICUT (.+)$',log,re.M)
    x.update(Q=len(q),stages=dict(zip(PHASE,meta['qflow'],strict=True)),
             fit=list(map(int,fit[1].split())) if fit else None,
             multicut=multi[1].decode() if multi else None,wall=meta['wall'],cpu=meta['cpu'],
             internal_margin=meta['model_headroom_us'])
    return x,q,g
def replay(raw,q,g,exe):
    n,m,Q,L,W=map(int,raw.splitlines()[0].split());_,d=weights(raw)
    v=lambda a:' '.join(map(str,a)).encode()
    buf=[v((n,m,L,W)),raw.splitlines()[1],*raw.splitlines()[2:2+n],v((len(q),))]
    for q0 in q:
        buf.append(v((len(q0),*q0)))
        for e in mst(q0,d):buf.append(v(e))
    for c in g:buf.append(v(c))
    inp=b'\n'.join(buf)+b'\n'
    u=subprocess.run([exe,'0','500'],input=inp,capture_output=True,check=True,timeout=5)
    rows=iter(u.stdout.splitlines());r,nc,fit=map(int,next(rows).split())
    assert r==32
    z=0
    for c in g:
        n,*ww=map(int,next(rows).split())
        if len(c)<=L:
            assert n==0 and not ww;continue
        T=list(zip(ww[::2],ww[1::2],strict=True))
        assert len(T)==n==len(c)-1 and len(set(connect(c,T).values()))==1
        z+=sum(d(*e) for e in T)
    assert next(rows,None) is None
    return dict(big_cost=z,queries=len(q),conditional_fit_count=r,constraints=nc,fit_us=fit,fixture_sha=sha(inp),out_sha=sha(u.stdout))
def main():
    p=argparse.ArgumentParser()
    for q in ('inputs','trial','replay','lock','out'):p.add_argument(q,type=Path)
    p.add_argument('--only',action='store_true')
    a=p.parse_args();os.sched_setaffinity(0,{6});D=a.inputs;F=a.trial
    data=[]
    for z in json.loads((D/'original.json').read_text()):
        label=z['split']+'-'+z['file']
        f=F/(label+'.json')
        if z['flags'] or not f.is_file():continue
        x=json.loads(f.read_text());pnl=x['arms']['joint']['score']-x['arms']['strong']['score']
        data.append((z,label,x,pnl))
    assert any(k[1]=='v4_natural70-0045' for k in data)
    chosen=[u for u in data if u[1]=='v4_natural70-0045']
    if not a.only:
        assert (F/'summary.json').is_file()
        chosen += [u for u in sorted(data,key=lambda u:(-u[3],u[1])) if u[3]>0 and u[1]!=chosen[0][1]][:4]
    out=[]
    for z,label,x,pnl in chosen:
        raw=(D/z['split']/'in'/(z['file']+'.txt')).read_bytes()
        assert sha(raw)==z['sha256']==x['sha256']
        row=dict(label=label,sha=z['sha256'],actual={},frozen={})
        q={};g={}
        for k,b in x['arms'].items():
            def art(typ,name):
                u=gzip.decompress((F/(label+'-'+k+'.'+typ+'.gz')).read_bytes())
                assert sha(u)==b[name]
                return u
            y,q[k],g[k]=actual(raw,art('out','out_sha256'),art('log','log_sha256'),b)
            row['actual'][k]=y
        keep=('joint','strong');count=min(len(q[k]) for k in keep)
        with a.lock.open('r') as f:
            fcntl.flock(f,fcntl.LOCK_EX)
            for i in keep:
                for k in keep:
                    x=replay(raw,q[k],g[i],a.replay)
                    if x['queries']!=count:y=replay(raw,q[k][:count],g[i],a.replay)
                    else:y=x
                    row['frozen'][i+'/'+k]=dict(full=x,common=y)
        j=row['actual']['joint'];s=row['actual']['strong']
        row['delta']={k:j[k]-s[k] for k in ('score','memb_bound','tr_tree_regret','large_best','large_output',
            'large_true_MST_edges_seen','large_true_MST_edges_seen_unmixed','Q','internal_margin')}
        assert row['delta']['score']==row['delta']['memb_bound']+row['delta']['tr_tree_regret']
        out.append(row)
        print(label,'delta',row['delta'],'Q split',j['stages']['adapt'],s['stages']['adapt'],'frozen', {
            k:(b['full']['big_cost'],b['common']['big_cost']) for k,b in row['frozen'].items()},flush=True)
    a.out.write_text(json.dumps(out,indent=2)+'\n')
if __name__=='__main__':main()
