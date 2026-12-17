import csv,hashlib,json
from pathlib import Path
f=Path("run/frozen")
sha=lambda b:hashlib.sha256(b).hexdigest()
fsha=lambda p:sha(p.read_bytes())
m=json.loads((f/"manifest.json").read_bytes())
assert fsha(f/"manifest.json")=="5fc68cf3db8172b841f0f4ac4bec2867236ceb7c34cb3439fba89990c98c98ed"
assert fsha(Path("run_q16_medium_gate.py"))==m["runner_sha"]
assert fsha(Path("PRE_REG_Q16_MEDIUM.md"))==m["register_sha"]
assert fsha(f/"inventory.json")==m["exclusion_sha"]
priorS=set(map(int,(f/"excluded-seeds.txt").read_text().split()))
priorH=set((f/"excluded-input-sha256.txt").read_text().split())
priorC=set((f/"excluded-canonical-sha256.txt").read_text().split())
def label(k,t,d):
 if 15<=k<=20 and 14000<=t<24000:
  return f'K{int(k>=17)+int(k>=19)}-T{int(t>=16000)+int(t>=20000)}-D{int(d>=100)+int(d>=1000)}'
 if k>=15 and t<=6000:return 'off-short'
 if k>=15 and t<14000:return 'off-between'
 if k>=15 and 24000<=t<28000:return 'off-at-24k'
 if k>=15 and t>=30000:return 'off-long'
 if 7<=k<=14 and t>=14000:return 'off-mid-K'
 if k==6 and t>=16006:return 'off-K6'
def sm(i):
 mask=(1<<64)-1
 z=(0x6a484816ab7d0473+(i+1)*0x9e3779b97f4a7c15)&mask
 z=((z^(z>>30))*0xbf58476d1ce4e5b9)&mask
 z=((z^(z>>27))*0x94d049bb133111eb)&mask
 return z^(z>>31)
picked={};seen=set();records=[]
for b,v in enumerate(m["streams"]):
 pool=[(i,sm(i)) for i in range(1024*b,1024*b+1024) if sm(i) not in priorS]
 assert len(pool)==v["n"] and v["block"]==b
 for path,key in [(f/f"meta{b}.csv","metadata_sha"),(f/f"seeds{b}.txt","seeds_sha")]:assert fsha(path)==v[key]
 assert [s for _,s in pool]==list(map(int,(f/f"seeds{b}.txt").read_text().split()))
 table=list(csv.DictReader((f/f"meta{b}.csv").open()))
 assert len(table)==len(pool)
 for j,((i,s),row) in enumerate(zip(pool,table,strict=True)):
  p=f"gen{b}/{j:04d}.txt";assert row["file"]==f"{j:04d}" and s==int(row["seed"]) and s not in seen;seen.add(s)
  raw=(f/p).read_bytes();n,k,h,t,d=map(int,raw.splitlines()[0].split());assert (n,h,k,t,d)==(20,1000,*map(int,[row["K"],row["T"],row["D"]]))
  v=(sha(raw),sha(b" ".join(raw.split())),s,i,k,t,d,p)
  records.append(v)
  if label(k,t,d):picked.setdefault(label(k,t,d),v)
assert m["status"]=="frozen" and not m["missing"] and not m["collision"]
assert len(picked)==len(m["rows"])==33
assert len({r["input_sha"] for r in m["rows"]})==len({r["canonical_sha"] for r in m["rows"]})==33
assert sum(r["scope"]=="main" for r in m["rows"])==27
for i,r in enumerate(m["rows"]):
 k=r["id"];x=picked[k]
 assert tuple(r[c] for c in ("input_sha","canonical_sha","seed","index","K","T","D","source"))==x
 assert r["order"]==("ABD","BDA","DAB","ADB","DBA","BAD")[i%6]
 assert x[0] not in priorH and x[1] not in priorC
 assert (f/r["file"]).read_bytes()==(f/r["source"]).read_bytes()
with open("issued-all.csv","w") as p:
 w=csv.writer(p);w.writerow(("input_sha","canonical_sha","seed","index","K","T","D","source"));w.writerows(records)
print(json.dumps(dict(generated=len(records),indexed_blocks=len(m["streams"]),cohort=33,main=27,off=6,issued_sha=fsha(Path("issued-all.csv")),manifest_sha=fsha(f/"manifest.json"))))
