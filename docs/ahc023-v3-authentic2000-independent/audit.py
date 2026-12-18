#!/usr/bin/env python3
import argparse, csv, gzip, hashlib, json, pathlib, sqlite3, statistics, subprocess, tempfile
from collections import Counter, defaultdict
from contextlib import closing

p=argparse.ArgumentParser()
p.add_argument('root',type=pathlib.Path)
p.add_argument('checker',type=pathlib.Path)
paths=p.parse_args()
root=paths.root.resolve(); w=root/'run/v3-authentic2000'
oldrun=root/'run/v1-authentic2000'; oldstage=root/'stage/ahc023-v1-authentic2000-final'
meta=root/'run/auth-v1-official-metadata'
def sha(data): return hashlib.sha256(data).hexdigest()
def digest(p): return sha(p.read_bytes())
def get(p): return json.loads(p.read_text())
ids=[f'{i:04d}' for i in range(2000)]
# Deliberately refuse to load any score or input before all rows and summary exist.
assert (w/'SUMMARY.json').is_file()
assert set(x.name for x in (w/'cases').iterdir() if x.is_dir())==set(ids)
for f in ('started.json','solver-complete.json','result.json','judge.txt','out.txt','stderr.txt'):
    assert all((w/'cases'/i/f).is_file() for i in ids)
scope='d90d683acade6ef1b8e068b937c24c2330894cb515b55429e3581c9a67f59497'
pins={
 meta/'seeds.txt':'0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32',
 meta/'result.csv':'34fbe2ecf682d2d6bc6472dff1e636911bca02cd937f627db678ca1cf53acd00',
 oldrun/'inputs.json':'6c584ac1df523382e0b3d86eeee3e6100b666224f01b9aec685390cb720a9676',
 oldstage/'SHA256SUMS':'459e92daca9a7d65a0295cde79140b20f2b59efb0197adaed368f26543fec2ca',
 root/'pub/candidate_composed_v3.cpp':'61cf09be33440a938683012a0555984365b207d495b73d28886602b197515b12',
 root/'run/candidate-composed-v3':'ee48cc74d9fecb6655be88faf01b60a4b7c88f4a0079a476a1fb305e00b975c4',
}
assert all(digest(f)==h for f,h in pins.items())
assert subprocess.run(['sha256sum','-c','SHA256SUMS'],cwd=oldstage,capture_output=True,check=True).returncode==0
seeds=list(map(int,(meta/'seeds.txt').read_text().split()))
assert len(set(seeds))==len(seeds)==len(ids)
mh=get(oldrun/'inputs.json')['raw_hashes']; assert len(mh)==2000
assert get(w/'approval.json')['scope_sha256']==scope
assert get(w/'input-preflight.json')['verified_raw_count']==2000
saved_old={}
for sh in sorted(oldstage.glob('cases-*.csv.gz')):
    with gzip.open(sh,'rt',newline='') as f:
        for r in csv.DictReader(f):
            i=r['file']
            assert i not in saved_old
            saved_old[i]=r
assert set(saved_old)==set(ids)
with tempfile.TemporaryDirectory(prefix='ahc023-v3-independent-') as d:
    t=pathlib.Path(d)
    (t/'in').symlink_to(oldrun/'in',target_is_directory=True)
    (t/'cases').symlink_to(w/'cases',target_is_directory=True)
    out=subprocess.run([str(paths.checker.resolve()),str(t)],capture_output=True,text=True,check=True).stdout
rep={}
for ln in out.splitlines():
    i,score,n,_,=ln.split()
    assert i not in rep
    rep[i]=(int(score),int(n))
assert set(rep)==set(ids)
cases=[]
strata=defaultdict(lambda:dict(cases=0,v3=0,v1=0))
for j,i in enumerate(ids):
    c=w/'cases'/i
    start,clk,row=[get(c/(x+'.json')) for x in ('started','solver-complete','result')]
    assert start['case']==row['file']==i and start['scope_sha256']==row['scope_sha256']==scope
    assert row['seed']==seeds[j]; d=row['d']; assert d==seeds[j]%4+1
    old=saved_old[i]; assert int(old['seed'])==seeds[j] and int(old['d'])==d
    assert digest(oldrun/'in'/f'{i}.txt')==mh[j]==row['input_sha256']==start['input_sha256']==old['input_sha256']
    for raw,k in ((c/'out.txt','out_sha256'),(c/'stderr.txt','stderr_sha256')):
        assert digest(raw)==clk[k]==row[k]
    for k in ('rc','timed_kill','wall_ms','rss_kib'):
        assert clk[k]==row[k]
    assert clk['rc']==0 and clk['timed_kill'] is False and 0<clk['wall_ms']<1900 and 0<clk['rss_kib']<1048576
    v1=int(old['official_score']); new,n=rep[i]
    assert row['previous_v1']==v1==int(old['independent_score'])==25*int(old['raw_area'])
    assert row['official']==row['independent']==25*row['credited_days']==new>=0
    assert (c/'judge.txt').read_text()==f'Score = {new}\n'
    s=strata[d];s['cases']+=1;s['v3']+=new;s['v1']+=v1
    cases.append((i,v1,new,clk['wall_ms'],clk['rss_kib']))
assert all(strata[d]['cases']==500 for d in range(1,5))
ranks=[]
with (meta/'result.csv').open(newline='') as f:
    r=csv.reader(f); assert next(r)[0]=='raw'
    for line in r:
        assert len(line)==2001 and line[0]
        val=sum(max(0,int(s)) for s in line[1:])
        assert val%25==0
        ranks.append((line[0],val))
assert len(ranks)==len({name for name,v in ranks})==909
with closing(sqlite3.connect(':memory:')) as db:
    db.execute('create table cases(i text primary key,v1 integer,score integer,wall real,rss integer)')
    db.executemany('insert into cases values(?,?,?,?,?)',cases)
    db.execute('create table reference(name text primary key, score integer)')
    db.executemany('insert into reference values(?,?)',ranks)
    older,new,win,tie,loss,maxwall,maxrss=db.execute('select sum(v1),sum(score),sum(score>v1),sum(score=v1),sum(score<v1),max(wall),max(rss) from cases').fetchone()
    rank,same=db.execute('select 1+sum(score>?),sum(score=?) from reference',(new,new)).fetchone()
    winner=db.execute('select name,score from reference order by score desc limit 1').fetchone()
    above=db.execute('select name,score from reference where score>? order by score,name limit 1',(new,)).fetchone()
    below=db.execute('select name,score from reference where score<? order by score desc,name limit 1',(new,)).fetchone()
assert winner==('sugim48',1782120500) and older==1698134600
assert win+tie+loss==2000
mine=dict(cases=2000,native_legal=2000,independent_legal=2000,score=new,v1_reference=older,delta=new-older,
          wins=win,ties=tie,losses=loss,original_first=winner[1],original_leader=winner[0],gap=winner[1]-new,
          rank_equivalent=rank,other_tied_rows=same,strict_historical_first_exceeded=new>winner[1],
          tied_historical_first=new==winner[1],max_wall_ms=maxwall,max_rss_kib=maxrss,
          median_wall_ms=statistics.median(x[3] for x in cases),worst_delta=min(x[2]-x[1] for x in cases),
          d={str(d):s for d,s in strata.items()},official_submission=False)
f=get(w/'SUMMARY.json')
for k,x in mine.items(): assert f[k]==x, k
print(json.dumps(dict(**mine,next_higher=above,next_lower=below,standing_rows=len(ranks),
    cpp_full_construction_equal=2000,raw_input_sha_verified=2000,scope_sha256=scope),indent=2))
