#!/usr/bin/env python3
"""Create transferable complete official-benchmark shards; never keep partial CSVs."""
import argparse,csv,hashlib,json,tarfile
from pathlib import Path
from gzip import GzipFile
p=argparse.ArgumentParser()
for k in ('raw','out','scope','meta'):p.add_argument(k,type=Path)
p.add_argument('--min',type=int,default=1)
a=p.parse_args()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
freeze=json.loads(a.scope.read_text())
ledger=json.loads((a.raw/'manifest.json').read_text())
assert ledger['freeze_sha256']==sha(a.scope)
assert freeze['original_input_manifest']==sha(a.meta)
complete=[]
for p in sorted(a.raw.glob('full-*.json')):
    r=json.loads(p.read_text())
    q=p.with_suffix('.csv')
    if not q.exists():continue
    assert r['sha256']==sha(q) and r['freeze']==ledger['freeze_sha256']
    tab=list(csv.DictReader(q.open()))
    assert len(tab)==2*r['count'] and len({t['file'] for t in tab})==r['count']
    complete.append((p,q))
assert len(complete)>=a.min,(len(complete),a.min)
with a.out.open('wb') as raw:
    with GzipFile(fileobj=raw,mode='wb',mtime=0,filename='') as out:
        with tarfile.open(fileobj=out,mode='w') as t:
            def put(p,arc):
                i=t.gettarinfo(str(p),arc)
                i.uid=i.gid=0;i.mtime=0;i.uname=i.gname=''
                with p.open('rb') as f:t.addfile(i,f)
            for p,q in complete:
                put(p,'authentic/'+p.name);put(q,'authentic/'+q.name)
            put(a.raw/'manifest.json','authentic/manifest.json')
            put(a.scope,'publication/formal_freeze.json');put(a.meta,'publication/formal_inputs.csv')
print(json.dumps(dict(shards=len(complete),files=[p.stem for p,q in complete],
    sha256=sha(a.out),bytes=a.out.stat().st_size),indent=2))
