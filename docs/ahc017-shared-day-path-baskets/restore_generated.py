#!/usr/bin/env python3
"""Restore a generated-only partial or full research checkpoint in a new directory."""
import argparse,hashlib,json,tarfile
from pathlib import Path,PurePosixPath
p=argparse.ArgumentParser()
p.add_argument('archive',type=Path)
p.add_argument('destination',type=Path)
a=p.parse_args()
folder=a.destination.resolve()
assert not folder.exists(),folder
folder.mkdir(parents=True)
with tarfile.open(a.archive,'r:gz') as f:
    m=f.getmembers()
    for x in m:
        file=PurePosixPath(x.name)
        assert not file.is_absolute() and '..' not in file.parts and file.parts[0]=='generated-replay'
        assert x.isdir() or x.isfile()
        dst=folder.joinpath(*file.parts[1:])
        if x.isdir():
            dst.mkdir(parents=True,exist_ok=True)
        else:
            dst.parent.mkdir(parents=True,exist_ok=True)
            assert not dst.exists()
            dst.write_bytes(f.extractfile(x).read())
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
listed={}
for line in (folder/'FILES_SHA256.txt').read_text().splitlines():
    h,s=line.split('  ',1)
    q=folder/s
    assert q.is_relative_to(folder) and sha(q)==h
    listed[s]=h
assert set(listed)=={str(q.relative_to(folder)) for q in folder.rglob('*') if q.is_file() and q.name!='FILES_SHA256.txt'}
for key,row in json.loads((folder/'SNAPSHOT.json').read_text()).items():
    path=folder/row['cohort']
    d=path/(key+'.shards')
    assert (d/'plan.json').exists()
    samples=json.loads((path/'manifest.json').read_text())
    expected=json.loads((d/'plan.json').read_text())['cases']
    assert expected=={q['file']:q['input_sha'] for q in samples}
    solved=0;scored=0
    for file in sorted(d.glob('[0-9]*.json')):
        vals=file.name.split('.')
        if len(vals)!=3:continue
        case,arm,_=vals; solved+=1;r=json.loads(file.read_text())
        f=path/(case+'.'+arm+'.'+key+'.out')
        assert sha(f)==r['out_sha'] and r['input_sha']==expected[case]
        g=d/(case+'.'+r['out_sha']+'.score.json')
        if g.is_file():
            d0=json.loads(g.read_text())
            assert d0['out_sha']==r['out_sha'] and d0['input_sha']==expected[case] and not d0['bad']
            scored+=1
    assert solved==row['solved'] and scored==row['scored']
    print(f'{key}: restored {solved} outputs, {scored} dual-scored records')
