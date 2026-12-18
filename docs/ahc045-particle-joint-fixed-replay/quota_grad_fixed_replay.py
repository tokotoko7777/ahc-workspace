#!/usr/bin/env python3
import argparse,fcntl,gzip,hashlib,json,os,subprocess
from pathlib import Path
from compare_locked import weights,mst,connect
from matching_tape import tape
sha=lambda b:hashlib.sha256(b).hexdigest()

def main():
    p=argparse.ArgumentParser()
    for v in ('root','lock','out'):p.add_argument(v,type=Path)
    a=p.parse_args();r=a.root.resolve();os.sched_setaffinity(0,{6})
    cohort=r/'factor_inputs'
    cases=json.loads((cohort/'original.json').read_text())
    a.out.mkdir(exist_ok=True)
    variant={6:r/'axis_replay1',32:r/'axis_replay_full32'}
    line=lambda z:' '.join(map(str,z)).encode()
    meta={'comparison':'fixed tape/partition, no deadline semantics','manifest':sha((cohort/'original.json').read_bytes()),
          'bins':{k:sha(v.read_bytes()) for k,v in variant.items()}}
    (a.out/'meta.json').write_text(json.dumps(meta,indent=2)+'\n')
    allrows=[]
    fixed=('base','quota')
    for j,z in enumerate(cases):
        label=z['split']+'-'+z['file']
        output=a.out/(label+'.json')
        if output.is_file():
            allrows.append(json.loads(output.read_text()));continue
        trial=r/'trial_factor'
        old=json.loads((trial/(label+'.json')).read_text())
        raw=(cohort/z['split']/'in'/(z['file']+'.txt')).read_bytes()
        assert sha(raw)==z['sha256']==old['sha256']
        n,m,Q,L,W=map(int,raw.splitlines()[0].split());sizes,d=weights(raw)
        tapes={};groups={};trees={};hashes={};query={}
        for k in fixed:
            qfile=trial/(label+'-'+k+'.out.gz')
            tr=gzip.decompress(qfile.read_bytes())
            assert sha(tr)==old['arms'][k]['out_sha256']
            q,G,T=tape(sizes,tr);tapes[k]=q;groups[k]=G;trees[k]=T;hashes[k]=sha(tr)
            payload=[]
            for S in q:
                payload.append(line([len(S),*S]))
                for e in mst(S,d):payload.append(line(e))
            query[k]=payload
        obj={k:{'true_big_mst':sum(d(*e) for G in groups[k] if len(G)>L for e in mst(G,d)),
                'true_small_output':sum(d(*e) for G,T in zip(groups[k],trees[k]) if len(G)<=L for e in T),
                'true_big_output':sum(d(*e) for G,T in zip(groups[k],trees[k]) if len(G)>L for e in T)}
              for k in fixed}
        for k in fixed:assert obj[k]['true_big_output']+obj[k]['true_small_output']==old['arms'][k]['score']
        row=dict(case=label,split=z['split'],input_sha=z['sha256'],tape_sha=hashes,
                 tape_queries={k:len(v) for k,v in tapes.items()},membership=obj,arms={})
        tasks=[(g,q,num) for g in fixed for q in fixed for num in variant]
        shift=j%len(tasks);tasks=tasks[shift:]+tasks[:shift]
        if j//len(tasks)%2:tasks.reverse()
        with a.lock.open('r') as lk:
            fcntl.flock(lk,fcntl.LOCK_EX)
            for g,q,num in tasks:
                token=[line([n,m,L,W]),raw.splitlines()[1],*raw.splitlines()[2:2+n],
                       line([len(tapes[q])]),*query[q],*(line(G) for G in groups[g])]
                payload=b'\n'.join(token)+b'\n'
                o=subprocess.run([variant[num],'0','500'],input=payload,capture_output=True,check=True,timeout=5)
                it=iter(o.stdout.splitlines());samples,ncompar,fit_us=map(int,next(it).split())
                assert samples==num,(label,g,q,num,samples,fit_us)
                length=0;actual=[]
                for G,T in zip(groups[g],trees[g]):
                    cnt,*edges=map(int,next(it).split())
                    if len(G)<=L:
                        assert cnt==0 and not edges;continue
                    R=list(zip(edges[::2],edges[1::2],strict=True))
                    assert len(R)==cnt==len(G)-1 and len(set(connect(G,R).values()))==1
                    length+=sum(d(*e) for e in R);actual.append(R)
                assert next(it,None) is None
                arm=f'{g}/{q}/{num}'
                row['arms'][arm]=dict(big=length,small_frozen=obj[g]['true_small_output'],
                                      heuristic_gap=length-obj[g]['true_big_mst'],samples=samples,
                                      comparisons=ncompar,fit_us=fit_us,fixture_sha=sha(payload),out_sha=sha(o.stdout))
        output.write_text(json.dumps(row,indent=2)+'\n')
        allrows.append(row)
        print(label,*(row['arms'][k]['big'] for k in sorted(row['arms'])),flush=True)
    def summary(rs):
        arms=sorted(rs[0]['arms'])
        score={k:sum(y['arms'][k]['big'] for y in rs) for k in arms}
        ideal={k:sum(y['membership'][k]['true_big_mst'] for y in rs) for k in fixed}
        # A marginal effect of G is independent of initial proxy score because
        # the roster is frozen. Difference in deltas is descriptive, not
        # equivalent to live interaction when changing early observations.
        each={(g,q):[y['arms'][f'{g}/{q}/32']['big']-y['arms'][f'{g}/{q}/6']['big'] for y in rs] for g in fixed for q in fixed}
        effect={f'{g}/{q}':{'sum':sum(x),'without_max':sum(x)-min(x),'W':sum(k<0 for k in x),'T':x.count(0),'L':sum(k>0 for k in x)}
                for (g,q),x in each.items()}
        return dict(cases=len(rs),score=score,ideal=ideal,fit_effect=effect,
                    same_source_change=sum(each['quota','quota'])-sum(each['base','base']),
                    difference_of_differences=sum(each['quota','quota'])-sum(each['quota','base'])
                       -sum(each['base','quota'])+sum(each['base','base']))
    status={'all':summary(allrows),'natural':summary([x for x in allrows if x['split'] in ('v3_nat','v4_natural70')])}
    (a.out/'summary.json').write_text(json.dumps(status,indent=2)+'\n')
    print(json.dumps(status,indent=2))
if __name__=='__main__':main()
