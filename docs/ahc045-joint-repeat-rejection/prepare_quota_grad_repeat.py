#!/usr/bin/env python3
"""Restore already graded development inputs only; no new seed or official body."""
import argparse,collections,csv,gzip,hashlib,io,json,re,subprocess,tarfile
from pathlib import Path

sha=lambda b:hashlib.sha256(b).hexdigest()
archive_pin='b481ab2fd340ff60b11e0c9e4795f6e69335109daa927e9497fa1b2d43521688'
official_pin='e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618'
exclusion_pin='3ef583a99d8841c8750cc8d557676c1b17d9161730364458a6c8cb25383d5ac9'

def parse_shape(raw):
    v=list(map(int,raw.split()));n,m,q,l,w=v[:5]
    G=v[5:5+m];z=v[5+m:5+m+4*n];xy=v[5+m+4*n:]
    assert len(G)==m and sum(G)==n and len(z)==4*n and len(xy)==2*n
    cities=list(zip(z[::4],z[1::4],z[2::4],z[3::4],xy[::2],xy[1::2],strict=True))
    assert all(0<=a<=x<=b<=10000 and 0<=c<=y<=d<=10000 for a,b,c,d,x,y in cities)
    return n,m,q,l,w,G,cities

def canonical(raw):
    n,m,q,l,w,G,c=parse_shape(raw)
    def pack(rows):return json.dumps([[n,m,q,l,w],sorted(G),rows],separators=(',',':')).encode()
    strict=sha(pack(c))
    best=None
    for axis in range(2):
        for fx in range(2):
            for fy in range(2):
                out=[]
                for a,b,c0,d,x,y in c:
                    if axis:a,b,c0,d,x,y=c0,d,a,b,y,x
                    if fx:a,b,x=10000-b,10000-a,10000-x
                    if fy:c0,d,y=10000-d,10000-c0,10000-y
                    out.append((a,b,c0,d,x,y))
                data=pack(sorted(out))
                if best is None or data<best:best=data
    k=sum(v-1 for v in G if v>l)
    return strict,sha(best),k/(n-m) if n!=m else 0.

def main():
    p=argparse.ArgumentParser()
    for key in ('root','archive','out'):p.add_argument(key,type=Path)
    a=p.parse_args();root=a.root.resolve();out=a.out.resolve();out.mkdir(exist_ok=True)
    assert sha(a.archive.read_bytes())==archive_pin
    official_raw=(root/'materials/seeds.txt').read_bytes()
    assert sha(official_raw)==official_pin
    excluded_file=(root/'stage/EXCLUDED_CASE_SEEDS.txt').read_bytes()
    assert sha(excluded_file)==exclusion_pin
    official_system=set(map(int,official_raw.split()));distribution=set(range(100));off=official_system|distribution
    exclusion=set(map(int,excluded_file.split()))
    assert off<=exclusion
    recent_seeds=set();recent_raws=set();recent_norm=set();recent_geo=set()
    for src in ('dev','dev_repeat'):
        for row in json.loads((root/src/'original.json').read_text()):
            raw=(root/src/row['split']/'in'/(row['file']+'.txt')).read_bytes()
            assert row['sha256']==sha(raw)
            s,h,f=canonical(raw)
            recent_seeds.add(int(row['seed']));recent_raws.add(sha(raw));recent_norm.add(s);recent_geo.add(h)
    assert len(recent_seeds)==len(recent_raws)==len(recent_norm)==len(recent_geo)==37
    import sys
    sys.path.insert(0,str(root/'evidence/tests'))
    from independent import score
    with tarfile.open(fileobj=io.BytesIO(gzip.decompress(a.archive.read_bytes())),mode='r:') as f:
        names=set(f.getnames());raw=lambda name:f.extractfile(name).read()
        manifests={}
        for name in sorted(names):
            if name.startswith('evidence/dev/') and name.endswith('/manifest.json'):
                j=json.loads(raw(name));manifests[j['split']]=j
        archive_seeds={int(x['seed']) for u in manifests.values() for x in u['rows']}
        manifest_raw={x['sha256'] for u in manifests.values() for x in u['rows']}
        archive_exclusion=set(map(int,raw('evidence/history/excluded-used-seeds.txt').split()))
        assert archive_seeds|archive_exclusion<=exclusion
        assert not (archive_seeds&off)
        assert recent_seeds<=archive_seeds
        historical={}
        for name in sorted(names):
            if not name.startswith('evidence/results/') or not name.endswith('.csv'):continue
            leaf=Path(name).stem;split=leaf.split('-',1)[-1]
            if split not in manifests:continue
            for row in csv.DictReader(raw(name).decode().splitlines()):
                if float(row['wall'])>=2 or not row['score'].isdigit():continue
                file=row['file'];prefix=f"evidence/raw/{leaf}/{file}-{row['arm']}"
                if prefix+'.log.gz' not in names or prefix+'.out.gz' not in names:continue
                dialogue=gzip.decompress(raw(prefix+'.out.gz'))
                logs=gzip.decompress(raw(prefix+'.log.gz'))
                hit=re.search(rb'^Score = (\d+)$',logs,re.M)
                if not hit or sha(dialogue)!=row['output_sha'] or int(hit[1])!=int(row['score']):continue
                historical.setdefault((split,file),dict(row=row,prefix=prefix,entry=name))
        eligible=[]
        for split,m in sorted(manifests.items()):
            for v in m['rows']:
                k=(split,v['file'])
                if k not in historical or int(v['seed']) in (off|recent_seeds) or v['sha256'] in recent_raws:continue
                h=historical[k]['row']
                assert (v['seed'],v['sha256'],v['M'],v['L'],v['W'])==(h['seed'],h['input_sha'],h['m'],h['l'],h['w'])
                eligible.append(dict(split=split,flags=m['flags'],**v))
        splits=['b_giant','b_small','v2_dense','v2_thin','v3_thin','v4_large','v4_short']
        chosen=[];strata=collections.Counter()
        for v in eligible:
            l,m=int(v['L']),int(v['M']);flags=v['flags'];s=v['split']
            if not flags and l<=6:key='natural_low'
            elif not flags:
                key=f"natural_control_L{'7–10' if l<=10 else '11–15'}_M{0 if m<50 else 1 if m<150 else 2}"
                if strata[key]>=2:continue
            elif s in splits:
                key='stress_'+s
                if strata[key]>=2:continue
            else:continue
            strata[key]+=1;chosen.append(dict(v,selection_role=key))
        assert len(chosen)>=32
        selected_seeds=set();selected_raws=set();selected_norm=set();selected_geo=set();full=[]
        for split in sorted({z['split'] for z in chosen}):
            v=[z for z in chosen if z['split']==split];group=out/split
            group.mkdir(exist_ok=True)
            seeds=group/'seeds.txt';seeds.write_text(''.join(str(x['seed'])+'\n' for x in v))
            temp=group/'restored';data=group/'in';data.mkdir(exist_ok=True)
            gen=root/'materials/tools/target/release/gen'
            assert all(int(x['seed']) not in off|recent_seeds for x in v)
            subprocess.run([gen,seeds,'-d',temp,*v[0]['flags']],check=True)
            for i,x in enumerate(v):
                b=(temp/f'{i:04d}.txt').read_bytes()
                assert sha(b)==x['sha256']
                norm,geo,frac=canonical(b)
                assert int(x['seed']) not in selected_seeds and sha(b) not in selected_raws|recent_raws
                assert norm not in selected_norm|recent_norm and geo not in selected_geo|recent_geo
                selected_raws.add(sha(b));selected_norm.add(norm);selected_geo.add(geo);selected_seeds.add(int(x['seed']))
                past=historical[(split,x['file'])]
                dialogue=gzip.decompress(raw(past['prefix']+'.out.gz'))
                assert score(b,dialogue)['score']==int(past['row']['score'])
                path=data/(x['file']+'.txt');path.write_bytes(b)
                full.append(dict(x,history_result=past['entry'],history_stdout_sha=past['row']['output_sha'],
                                 canonical=norm,geometric_duplicate=geo,large_road_share=frac))
        (out/'original.json').write_text(json.dumps(full,indent=2)+'\n')
        focus=[x for x in full if int(x['L'])<=6 and x['large_road_share']>=.6]
        (out/'analysis_scope.txt').write_text(''.join(x['split']+':'+x['file']+'\n' for x in focus))
        summary=dict(official_system_count=len(official_system),distributed_ids_count=len(distribution),
          official_union=len(off),archive_manifests=len(manifests),archive_seeds=len(archive_seeds),
          archive_exclusion=len(archive_exclusion),archive_known_raw_shas=len(manifest_raw),
          archive_exact_logged_cases=len(historical),skip_current_distinct=len(recent_seeds),
          exclusion_seed_union=len(exclusion),official_bodies_generated=0,new_seeds_generated=0,
          eligible_archived_measured_cases=len(eligible),chosen=len(full),
          chosen_in_scope=len(focus),chosen_natural=sum(not x['flags'] for x in full),strata=dict(strata),
          chosen_sha256=sha((out/'original.json').read_bytes()),archive_sha=archive_pin,
          official_overlap=0,recent_seed_overlap=0,recent_raw_overlap=0,recent_canonical_overlap=0,recent_geometric_duplicate_overlap=0)
        (out/'audit.json').write_text(json.dumps(summary,indent=2)+'\n')
        print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
