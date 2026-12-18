import csv,hashlib,json,tarfile
from pathlib import Path
from io import BytesIO
archive=Path('run/library/ahc023-joint-temporal-raw-20261216.tar.gz')
prefix='ahc023-joint-temporal-raw'
old='dev/stress/'
sha=lambda b:hashlib.sha256(b).hexdigest()
stage=Path('pub/issued-hash-only')
pack=archive.read_bytes();outer=sha(pack)
assert outer=='846f1bc53d1cc799d83e1648a0d576d9f019eb7f9f62e54bd1035d8dea00450a'
with tarfile.open(fileobj=BytesIO(pack)) as t:
    contents={m.name:m for m in t.getmembers()}
    def read(rel):
        m=contents[prefix+'/'+rel]
        assert m.isfile() and m.size<10_000_000
        return t.extractfile(m).read()
    check=read('SHA256SUMS')
    f={y.strip().removeprefix("./"):x for x,y in [line.split(maxsplit=1) for line in check.decode().splitlines()]}
    seeds=read(old+'seeds.txt')
    assert sha(seeds)==f[old+'seeds.txt']
    ids=list(map(int,seeds.split()))
    assert len(ids)==len(set(ids))==320
    manifest=read(old+'manifest.json')
    assert sha(manifest)==f[old+'manifest.json']
    blob=hashlib.sha1((f'blob {len(manifest)}\0').encode()+manifest).hexdigest()
    assert blob=='9f10f759cbaccdb6835457465e28684e2c1d44d1'
    signed={int(x['file']):x for x in json.loads(manifest)}
    assert len(signed)==32
    rows=[]
    for i,v in enumerate(ids):
        given=int.from_bytes(hashlib.sha256(f'20261216/ahc023/joint-route-window/4/stress/{i}'.encode()).digest()[:8],'big')
        assert v==((given&~3)|(i%4))
        rel=old+f'in/{i:04}.txt'
        b=read(rel);dig=sha(b)
        assert dig==f[rel]
        if i in signed:assert signed[i]['seed']==v and signed[i]['input_sha']==dig
        rows.append(dict(slot=i,seed=v,d=v%4+1,raw_sha256=dig,
          whitespace_normalized_sha256=sha(b' '.join(b.split())+b'\n'),
          manifest_overlap=int(i in signed)))
with (stage/'joint-original-hashes.csv').open('x',newline='') as w:
    out=csv.DictWriter(w,list(rows[0]),lineterminator='\n')
    out.writeheader();out.writerows(rows)
print('original archive stress signed seed/slots/hashes',len(rows),'previous Git rows',len(signed),'additional exact originals',len(rows)-len(signed))
print('archive',outer,'native generator not invoked; no other archive members used')
