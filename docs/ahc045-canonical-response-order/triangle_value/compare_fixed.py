#!/usr/bin/env python3
"""Frozen prefix only. Private true coordinates used in official-tape reply and post-selection evaluation."""
from pathlib import Path
from collections import Counter
from itertools import combinations
import argparse,gzip,hashlib,json,re,subprocess,sys,time
from compare_locked import mst,weights
from matching_tape import tape
from official_response_tape import capture

def sha(b):
    return hashlib.sha256(b).hexdigest()

def manifests(D):
    seen=set()
    for group,history in [('dev','trial1'),('repeat2_inputs','trial_joint_repeat2')]:
        for c in json.loads((D/group/'original.json').read_bytes()):
            if int(c['M'])<150: continue
            raw=(D/group/c['split']/'in'/(c['file']+'.txt')).read_bytes()
            assert sha(raw)==c['sha256']
            counts=Counter(map(int,raw.splitlines()[1].split()))
            if counts[2]+counts[3]<16 or not counts[3]:continue
            assert c['sha256'] not in seen;seen.add(c['sha256'])
            name=c['split']+'-'+c['file']
            yield c,group,history,name

def read_tape(D,entry):
    c,group,history,name=entry
    raw=(D/group/c['split']/'in'/(c['file']+'.txt')).read_bytes()
    run=json.loads((D/history/(name+'.json')).read_bytes())
    assert sha(raw)==c['sha256']==run['sha256']
    rec=run['arms']['base']
    assert rec['official']==rec['independent'] if 'official' in rec else True
    log=gzip.decompress((D/history/(name+'-base.log.gz')).read_bytes())
    out=gzip.decompress((D/history/(name+'-base.out.gz')).read_bytes())
    assert sha(log)==rec['log_sha256'] and sha(out)==rec['out_sha256']
    n=int(c['N']);sz,dist=weights(raw)
    qq,gg,ee=tape(sz,out)
    prefix=int(re.search(rb'^QFLOW (\d+)',log,re.M)[1])
    assert prefix<=len(qq)
    public=raw.splitlines()[:n+2]
    # No actual coordinate bytes passed to replay or used in any candidate feature.
    actual,prov=capture(D,raw,out,qq,prefix)
    q=[str(prefix).encode()]
    for w,reply in zip(qq[:prefix],actual,strict=True):
        q.append((' '.join(map(str,(len(w),*w)))).encode())
        q.extend(reply.splitlines())
    receipt_provenance={k:v for k,v in prov.items() if k!='hex'}
    return b'\n'.join(public+q)+b'\n',qq[:prefix],sz,dist,{**rec,'canonical_reply':receipt_provenance}

def exact_tree(z,d):
    if len(z)==1:return 0
    if len(z)==2:return d(*z)
    if len(z)==3:
        q=[d(*x) for x in combinations(z,2)]
        return sum(q)-max(q)
    return sum(d(*e) for e in mst(z,d))

def evaluate(D,home,entry):
    c,group,history,name=entry
    text,early,sz,dist,verified=read_tape(D,entry)
    t=time.monotonic()
    p=subprocess.run([home/'replay'],input=text,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=55)
    took=time.monotonic()-t
    lines=p.stdout.splitlines()
    for w,l in zip(early,lines[:len(early)],strict=True):
        a,*x=l.split()
        assert a==b'?' and tuple(map(int,x))==(len(w),*w)
    head,*outs=lines[len(early):]
    assert head.split()[:1]==[b'BEGIN']
    n,m,r=map(int,head.split()[1:])
    groups=[tuple(map(int,l.split())) for l in outs[:m]]
    assert sorted(v for g in groups for v in g)==list(range(n)) and list(map(len,groups))==sz
    initial=sum(exact_tree(g,dist) for g in groups)
    it=iter(outs[m:]); blocks=[]; or_lines=[];used=set()
    for _ in range(r):
        hd=next(it).split();assert hd[0]==b'BLOCK'
        k,j,offers,prep=map(int,hd[1:]);orig=tuple(map(int,next(it).split()))
        items=tuple(map(int,next(it).split()));fallback=tuple(map(int,next(it).split()))
        assert len(orig)==j and len(items)==k and not used.intersection(items)
        assert len(set(items))==k and len(set(orig))==j
        assert sorted(items)==sorted(x for h in orig for x in groups[h])
        used.update(items)
        ids=lambda mask:tuple(items[u] for u in range(k) if 1<<u&mask)
        assert sorted(tuple(sorted(ids(z))) for z in fallback)==sorted(tuple(sorted(groups[h])) for h in orig)
        cnt=Counter(sz[h] for h in orig)
        actual={sum(1<<u for u in s):exact_tree(tuple(items[u] for u in s),dist)
                for q in sorted(cnt) for s in combinations(range(k),q)}
        assert len(actual)==offers
        base=sum(actual[u] for u in fallback)
        row=dict(group_ids=orig,cities=k,offers=offers,prep_us=prep,fallback=base,arms=[])
        for a in range(7):
            arm,ok,nodes,bounded,dt,cost,*masks=next(it).split()
            assert int(arm)==a and int(ok) in (0,1)
            masks=tuple(map(int,masks))
            assert len(masks)==j
            assert len(set(masks))==j and sum(z.bit_count() for z in masks)==k
            assert Counter(z.bit_count() for z in masks)==cnt
            assert set(x for z in masks for x in ids(z))==set(items)
            row['arms'].append(dict(ok=bool(int(ok)),nodes=int(nodes),bounded=int(bounded),
                us=int(dt),cost=float(cost),masks=masks,score=sum(actual[z] for z in masks),
                moved=sum(z.bit_count() for z in masks if z not in fallback)))
        available=all(q['ok'] for q in row['arms'])
        row['all_complete']=available
        if available:
            or_lines.append(' '.join(str(z) for z in [k,cnt[1],cnt[2],cnt[3],offers]))
            or_lines.extend(f'{mask} {cost}' for mask,cost in sorted(actual.items()))
            or_lines.append(' '.join(map(str,fallback)))
        blocks.append(row)
    assert next(it,None) is None
    out=subprocess.run([home/'oracle'],input=('\n'.join(or_lines)+'\n').encode(),
           stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=22)
    oracles=iter(out.stdout.splitlines())
    new=[initial]*7; sub=[0]*7; available=0;opt=initial
    for row in blocks:
        if not row['all_complete']:continue
        true_opt, oracle_nodes=map(int,next(oracles).split())
        assert true_opt<=row['fallback'] and all(true_opt<=z['score'] for z in row['arms'])
        row['best_hidden']=true_opt;row['oracle_nodes']=oracle_nodes
        opt+=true_opt-row['fallback'];available+=1
        for a,z in enumerate(row['arms']):
            new[a]+=z['score']-row['fallback']
            sub[a]+=z['score']
    assert next(oracles,None) is None
    return dict(case=name, input_sha=sha((D/group/c['split']/'in'/(c['file']+'.txt')).read_bytes()),
        cohort=group,natural=not c.get('flags'),L=int(c['L']),M=int(c['M']),W=int(c['W']),
        prefix=len(early),canonical_reply=verified['canonical_reply'],fixed_public_reply_sha=sha(text),replay_sha=sha(p.stdout),wall=took,
        old_group_bound=initial,matched_oracle_bound=opt,all_arms=new,sub_arms=sub,
        eligible=available,partial=len(blocks)-available,details=blocks)

def assess(rows,key):
    y=list(zip(*(a[key] for a in rows),strict=True))
    sum_tot=[sum(x) for x in y]
    pairs={}
    for a,b in ((0,3),(1,3),(1,2),(0,2),(0,6),(4,6),(4,5),(0,5)):
        diff=[v-u for u,v in zip(y[a],y[b])]
        pct=[100*(v-u)/max(1,u) for u,v in zip(y[a],y[b])]
        worst=max(range(len(rows)),key=lambda k:pct[k])
        pairs[f'{a}->{b}']=dict(pct=100*sum(diff)/max(1,sum_tot[a]),diff=sum(diff),
             without_largest_gain=sum(diff)-min(diff),W=sum(v<0 for v in diff),T=diff.count(0),
             L=sum(v>0 for v in diff),worst_case=rows[worst]['case'],worst_pct=pct[worst])
    return dict(cases=len(rows),costs=sum_tot,contrast=pairs)

def main():
    arg=argparse.ArgumentParser()
    arg.add_argument('root',type=Path)
    arg.add_argument('--freeze',action='store_true')
    a=arg.parse_args();D=a.root;home=Path(__file__).resolve().parent
    cases=list(manifests(D)); assert len(cases)==25
    doc=[dict(entry=r,origin=group,tape=trial,name=name) for r,group,trial,name in cases]
    manifest=home/'COHORT.json'
    if a.freeze:
        manifest.write_text(json.dumps(doc,indent=2)+'\n');print('manifest',sha(manifest.read_bytes()));return
    assert json.loads(manifest.read_bytes())==doc
    rows=[];rd=home/'runs';rd.mkdir(exist_ok=True)
    identity=sha(Path(__file__).read_bytes()+(home/'official_response_tape.py').read_bytes()+(home/'replay').read_bytes())
    for z in cases:
        fq=rd/(z[3]+'.json')
        base=json.loads(fq.read_bytes())if fq.is_file()else{}
        if base.get('manifest')!=identity:
            base=evaluate(D,home,z);base['manifest']=identity
            ftmp=fq.with_suffix('.tmp');ftmp.write_text(json.dumps(base));ftmp.replace(fq)
        rows.append(base)
        print(base['case'],base['prefix'],base['eligible'],base['partial'],base['all_arms'],base['matched_oracle_bound'],
              round(base['wall'],3),flush=True)
    res={}
    for name,which in {'all':lambda r:True,'prior':lambda r:r['prefix']<3,'posterior':lambda r:r['prefix']>=3,
        'outside_original':lambda r:r['cohort']=='repeat2_inputs','natural':lambda r:r['natural']}.items():
        v=[x for x in rows if which(x)]
        if v:res[name]=dict(full=assess(v,'all_arms'),tiles=assess(v,'sub_arms'))
    for k,x in res.items():
        print(k, x['full']['costs'], x['full']['contrast'], flush=True)
    q=dict(rows=rows,aggregate=res,initial=sum(v['old_group_bound'] for v in rows),
       oracle=sum(v['matched_oracle_bound'] for v in rows),eligible=sum(v['eligible'] for v in rows),
       partial=sum(v['partial'] for v in rows))
    thin=[dict((k,v) for k,v in x.items() if k!='details') for x in rows]
    (home/'KNOWN25_THIN.json').write_text(json.dumps({**q,'rows':thin},indent=2)+'\n')
    with gzip.open(home/'KNOWN25_ALL.json.gz','wt',compresslevel=6) as f:json.dump(q,f)
if __name__=='__main__': main()
