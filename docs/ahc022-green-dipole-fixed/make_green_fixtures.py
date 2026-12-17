from pathlib import Path
import base64,csv,hashlib,json,math,struct,zlib
Q=Path('layout-diagnostic')
sha=lambda b:hashlib.sha256(b).hexdigest()
manifest={a['file']:a for a in csv.DictReader((Q/'manifest.csv').open())}
items=[x for a in 'abc' for x in json.loads(Path(f'green-fixtures-{a}.json').read_text())]
assert {q['case'] for q in items}==set(manifest) and len(items)==8
for q in items:
    name=q['case']; fn=name+'.txt'; m=manifest[name]; L,N,S=map(q.get,('L','N','S'))
    p=(Q/'public'/fn).read_bytes();o=(Q/'layout-output'/fn).read_bytes()
    assert sha(p)==m['public_sha256'] and sha(o)==m['layout_sha256']
    a=list(map(int,p.split()));b=list(map(int,o.split()))
    assert a[:3]==b[:3]==[L,N,S] and len(a)==3+2*N
    delta,d=b[3:5]; assert len(b)==5+2*d+L*L
    old=b[5+2*d:]
    raw=zlib.decompress(base64.b64decode(q['code'],validate=True));assert len(raw)==q['bytes']==2*L*L
    assert sha(raw)==q['correction_sha256']
    correction=struct.unpack('<%dh'%(L*L),raw)
    def rnd(x):return math.floor(x+.5) if x>=0 else math.ceil(x-.5)
    def energy(t):
        return sum((t[y*L+x]-t[((y+1)%L)*L+x])**2+(t[y*L+x]-t[y*L+(x+1)%L])**2 for y in range(L) for x in range(L))
    for mode,board,expected in [('incumbent',old,q['oldE']),('uniform',[500+rnd((u-500)*q['scale']) for u in old],q['scaleE']),('green',[u+v for u,v in zip(old,correction)],q['newE'])]:
        assert all(0<=v<=1000 for v in board) and energy(board)==expected,(name,mode,energy(board),expected)
        dest=Q/'fixed-fixtures'/mode/fn;dest.parent.mkdir(parents=True,exist_ok=True)
        with dest.open('x') as f:f.write(f'{L} {N} {S} {d} {expected}\n'+' '.join(map(str,a[3:]+b[5:5+2*d]+board))+'\n')
