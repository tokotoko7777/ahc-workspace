#!/usr/bin/env python3
"""Checkpoint completed candidate/control shards without reading authentic contest cases."""
import argparse,hashlib,json,tarfile
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('work',type=Path)
p.add_argument('temporary',type=Path)
p.add_argument('archive',type=Path)
p.add_argument('cohort',nargs='+')
a=p.parse_args();root=a.work.resolve();dest=a.temporary.resolve()
assert not dest.exists() and not a.archive.exists()
dest.mkdir(parents=True)
sha=lambda b:hashlib.sha256(b).hexdigest()
summary={}
for name in a.cohort:
    assert name in ('fixed','aggdev','guarddev','devanchored','devrepeat','devwide','dev','pilot','holdout','stress','frontierdev','frontiercompare','frontierstress','frontierfixedlive','regretdev','frontierdev2','frontierfactor','scaffolddev','scaffoldfull','scaffoldprefixinit','scaffoldheld','scaffoldstress','counterinit','counterfull','counterfixed'),name
    parent=root/'run'/name
    manifest=(parent/'manifest.json').read_bytes()
    observed={r['file']:r['input_sha'] for r in json.loads(manifest)}
    path=dest/name;path.mkdir()
    (path/'manifest.json').write_bytes(manifest)
    for plan in sorted(parent.glob('*/*.json')):
        if plan.name!='plan.json':continue
        suite=plan.parent.name.removesuffix('.shards')
        bucket=path/plan.parent.name;bucket.mkdir()
        data=plan.read_bytes();profile=json.loads(data)
        assert profile['cases']==observed
        (bucket/'plan.json').write_bytes(data)
        kept=0;scored=0
        for record in sorted(plan.parent.glob('[0-9]*.*.json')):
            split=record.name.split('.')
            if len(split)!=3:continue
            inp,arm,_=split
            encoded=record.read_bytes();r=json.loads(encoded)
            if r['input_sha']!=observed[inp] or r['arm']!=arm:raise AssertionError(record)
            f=parent/(f'{inp}.{arm}.{suite}.out')
            buf=f.read_bytes();h=sha(buf)
            assert h==r['out_sha']
            (path/f.name).write_bytes(buf)
            (bucket/record.name).write_bytes(encoded)
            v=plan.parent/(f'{inp}.{h}.score.json')
            if v.exists():
                data=v.read_bytes();s=json.loads(data)
                assert s['score']>0 and s['bad']==0 and s['out_sha']==h and s['input_sha']==observed[inp]
                (bucket/v.name).write_bytes(data);scored+=1
            kept+=1
        wall=parent/(suite+'.wall.json')
        if wall.exists() and kept==len(observed)*len(profile['binaries']):
            (path/wall.name).write_bytes(wall.read_bytes())
        summary[suite]=dict(cohort=name,solved=kept,scored=scored,expected=len(observed)*len(profile['binaries']))
(dest/'SNAPSHOT.json').write_text(json.dumps(summary,indent=2)+'\n')
files=[f for f in dest.rglob('*') if f.is_file()]
(dest/'FILES_SHA256.txt').write_text(''.join(f'{sha(f.read_bytes())}  {f.relative_to(dest)}\n' for f in sorted(files)))
with tarfile.open(a.archive,'w:gz',compresslevel=6) as out:
    out.add(dest,arcname='generated-replay')
print(a.archive,sha(a.archive.read_bytes()));print(json.dumps(summary,indent=2))
