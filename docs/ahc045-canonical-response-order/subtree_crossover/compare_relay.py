#!/usr/bin/env python3
import argparse, gzip, json, subprocess, sys, time
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'triangle_value'))
from compare_fixed import exact_tree, read_tape, sha

def cohort(D):
    seen=set()
    for root,hist in [('dev','trial1'),('repeat2_inputs','trial_joint_repeat2')]:
        for c in json.loads((D/root/'original.json').read_bytes()):
            if int(c['M'])>150:continue
            raw=(D/root/c['split']/'in'/(c['file']+'.txt')).read_bytes()
            assert sha(raw)==c['sha256']
            s=list(map(int,raw.splitlines()[1].split()))
            total=sum(x-1 for x in s)
            if 2*sum(x-1 for x in s if x>int(c['L']))<total or sum(x>=4 for x in s)<2:continue
            assert c['sha256'] not in seen;seen.add(c['sha256'])
            tag=c['split']+'-'+c['file']
            yield c,root,hist,tag

def one(D, entry):
    c,origin,hist,name=entry
    s,prefix,sz,truth,rec=read_tape(D,entry)
    start=time.monotonic()
    out=subprocess.run([here/'replay'],input=s,stdout=subprocess.PIPE,stderr=subprocess.PIPE,
        check=True,timeout=55)
    wall=time.monotonic()-start
    lines=iter(out.stdout.splitlines())
    for v in prefix:
        a,*b=next(lines).split()
        assert a==b'?' and tuple(map(int,b))==(len(v),*v)
    hdr=next(lines).split()
    assert hdr[0]==b'BEGIN' and hdr[10]==b'CLOCK'
    n,m,all_pairs,tested,matrix,overflow,leaf_tried,one_tried,chunk_tried=map(int,hdr[1:10])
    t=list(map(int,hdr[11:]))
    assert len(t)==4
    group=[tuple(map(int,next(lines).split())) for _ in range(m)]
    assert list(map(len,group))==sz and sorted(x for g in group for x in g)==list(range(n))
    base=[exact_tree(g,truth) for g in group]
    before=sum(base)
    arms=[]
    for k in range(4):
        h0=next(lines).split()
        assert h0[0]==b'ARM'
        arm,proposed,j=map(int,h0[1:]);assert arm==k
        seen=set();real=0;pred=0;move=0;raw=[]
        for _ in range(j):
            vals=next(lines).split();a,b,z=map(int,vals[:3]);score=float(vals[3])
            assert a not in seen and b not in seen and a!=b and score>.005
            seen.add(a);seen.add(b)
            au,bu=(tuple(map(int,next(lines).split())) for _ in range(2))
            assert len(au)==sz[a] and len(bu)==sz[b] and sorted(au+bu)==sorted(group[a]+group[b])
            assert z==len(set(group[a])-set(au))==len(set(group[b])-set(bu))
            x=exact_tree(au,truth)+exact_tree(bu,truth)-base[a]-base[b]
            real+=x;pred+=score;move+=2*z
            raw.append(dict(A=a,B=b,ka=z,expected_proxy_gain=score,true_delta=x,after1=au,after2=bu))
        arms.append(dict(proposed=proposed,committed=j,scope=move,gain=pred,bound=before+real,changes=raw))
    assert next(lines,None) is None
    return dict(name=name,source=origin,natural=not c.get('flags'),M=m,L=int(c['L']),W=int(c['W']),
      Qprefix=len(prefix),canonical_reply=rec['canonical_reply'],input_sha256=c['sha256'],prefix_bytes_sha256=sha(s),replay_sha256=sha(out.stdout),
      baseline=before,all_pairs=all_pairs,tested_pairs=tested,matrix=matrix,overflow=overflow,
      candidate_evaluations=[leaf_tried,one_tried,chunk_tried],inner_us=t,wall=wall,arms=arms)

def assess(rows):
    all_costs=[sum(x['baseline'] for x in rows)]+[sum(x['arms'][i]['bound'] for x in rows) for i in range(4)]
    def cmp(A,B):
        val=lambda p,x:p['baseline'] if x==0 else p['arms'][x-1]['bound']
        a=[val(p,A) for p in rows];b=[val(p,B) for p in rows];d=[y-x for x,y in zip(a,b,strict=True)]
        i=max(range(len(rows)),key=lambda i:d[i]/a[i])
        return dict(delta=sum(d),pct=100*sum(d)/sum(a),leave_max=sum(d)-min(d),
              W=sum(z<0 for z in d),T=d.count(0),L=sum(z>0 for z in d),
              max_pct=100*d[i]/a[i],max_case=rows[i]['name'])
    return dict(cases=len(rows),costs=all_costs,total_moves=[sum(x['arms'][i]['committed'] for x in rows) for i in range(4)],
        total_city_churn=[sum(x['arms'][i]['scope'] for x in rows) for i in range(4)],
        total_proxy_gain=[sum(x['arms'][i]['gain'] for x in rows) for i in range(4)],
        compare={f'{a}->{b}':cmp(a,b) for a,b in [(0,1),(0,2),(0,3),(0,4),(1,3),(2,3),(1,4),(2,4)]})

def main():
    p=argparse.ArgumentParser()
    p.add_argument('root',type=Path)
    p.add_argument('--freeze',action='store_true')
    a=p.parse_args()
    cases=list(cohort(a.root));desc=[dict(entry=s,origin=o,trial=t,name=n) for s,o,t,n in cases]
    mf=here/'COHORT.json'
    if a.freeze:
        mf.write_text(json.dumps(desc,indent=2)+'\n');print(len(cases),sha(mf.read_bytes()));return
    assert json.loads(mf.read_bytes())==desc
    records=[];rd=here/'runs';rd.mkdir(exist_ok=True)
    identity=sha(Path(__file__).read_bytes()+(here.parent/'triangle_value/official_response_tape.py').read_bytes()+(here/'replay').read_bytes())
    for c in cases:
        fq=rd/(c[3]+'.json')
        s=json.loads(fq.read_bytes())if fq.is_file()else{}
        if s.get('manifest')!=identity:
            s=one(a.root,c);s['manifest']=identity
            ftmp=fq.with_suffix('.tmp');ftmp.write_text(json.dumps(s));ftmp.replace(fq)
        records.append(s)
        print(s['name'],s['Qprefix'],s['all_pairs'],s['tested_pairs'],s['baseline'],
            [u['bound'] for u in s['arms']],[u['committed'] for u in s['arms']],flush=True)
    agg={}
    for key,fun in [('all',lambda x:True),('lowL',lambda x:x['L']<=6),('wideL',lambda x:x['L']>6),
            ('natural',lambda x:x['natural']),('stress',lambda x:not x['natural']),
            ('applied',lambda x:x['arms'][2]['committed']>0)]:
        z=[x for x in records if fun(x)]
        if z:agg[key]=assess(z);print(key,agg[key])
    a=dict(rows=records,agg=agg)
    with gzip.open(here/'FIXED_FULL.json.gz','wt',compresslevel=6) as f:json.dump(a,f)
    for r in a['rows']:
        for arm in r['arms']:arm.pop('changes')
    (here/'FIXED_THIN.json').write_text(json.dumps(a,indent=2)+'\n')
if __name__=='__main__':main()
