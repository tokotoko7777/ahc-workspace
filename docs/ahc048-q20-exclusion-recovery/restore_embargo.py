from pathlib import Path
import csv,hashlib,json
H=lambda x: hashlib.sha256(x).hexdigest()
files=['excluded-seeds.txt','excluded-input-sha256.txt','excluded-canonical-sha256.txt']
ps=['d0548a9d8dfd0bc0d1d3eccca0f8da82fa7ed6ee097412e209f03a11df0ce43b','cd0cf6ab4b0918cb1f7f6b52449ba2e7f94883b7fe06c36715993d49d52aac45','7c6d949072012d7b0c11604b3599a0fbbe7c6373c701fd6fed16606e86d07561']
bs=[Path('base-'+p).read_bytes() for p in files]
assert [H(b) for b in bs]==ps
enc=lambda v:b''.join((str(i)+'\n').encode() for i in sorted(v))
ss=[set(map(int,bs[0].split())),set(bs[1].decode().split()),set(bs[2].decode().split())]
assert list(map(enc,ss))==bs and list(map(len,ss))==[12678,7699,7490]
raw=Path('issued-all.csv').read_bytes()
assert H(raw)=='e9440ef191daeb8bb8ccbae92b63668c9d0b1230f13b20523200c0d8b1556c10'
rr=list(csv.DictReader(raw.decode().splitlines()))
old=[len(s) for s in ss]
assert len(rr)==3072
ex=[{int(v['seed']) for v in rr},{v['input_sha'] for v in rr},{v['canonical_sha'] for v in rr}]
assert all(len(f)==len(rr) and not (v&f) for v,f in zip(ss,ex))
ss=[s|k for s,k in zip(ss,ex)]
assert list(map(len,ss))==[15750,10771,10562]
for k,t in ((14,24000),(15,23999),(20,23999),(15,24000),(20,24000)):
 b=(f'20 {k} 1000 {t} 10\n'+'0.00000 0.00000 0.00000\n'*(1000+k)).encode()
 assert H(b) not in ss[1] and H(b' '.join(b.split())) not in ss[2]
 ss[1].add(H(b));ss[2].add(H(b' '.join(b.split())))
for n in (519,1000):
 b=(f'20 4 {n} 64000 10\n0.00000 0.00000 0.00000\n0.20000 0.00000 0.00000\n0.00000 0.20000 0.00000\n0.00000 0.00000 0.20000\n'+'0.05000 0.05000 0.05000\n'*n).encode()
 assert H(b) not in ss[1] and H(b' '.join(b.split())) not in ss[2]
 ss[1].add(H(b));ss[2].add(H(b' '.join(b.split())))
out=list(map(enc,ss)); final=[H(x) for x in out]
assert list(map(len,ss))==[15750,10778,10569]
assert final==['47b9c4c868d4ba80f2cc16d599f3c28fbc338b83c47432f89f4dbf875094a9a0','b2f1bd2d3c081539b52dd9df5676b4242cd952e9a021b8d9cc044edce84c1c72','346741927109b48a41ee98f873a1ae2da15c5751d294360ec7c785e6bca0d65b']
for n,b in zip(files,out): Path(n).write_bytes(b)
print(json.dumps({'base_counts':old,'morton_full_issued':len(rr),'fixture_extra':7,'restored_final_counts':list(map(len,ss)),'restored_final_sha':dict(zip(files,final))},sort_keys=True,indent=2))
