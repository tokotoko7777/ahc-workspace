"""Second scorer plus SQL totals and rank; start only after formal completion."""
import argparse,csv,gzip,hashlib,json,subprocess,sqlite3
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--plan-only',action='store_true')
a=p.parse_args()
if a.plan_only:
    print('After completion only: independent C++ BFS replay; raw file SHA; original scores and SQL placement. No solver or generator invocation.')
    raise SystemExit(0)
w=Path('run/v1-authentic2000')
for n in ('SUMMARY.json','all-rows.json.gz'):
    assert (w/n).is_file(), 'do not inspect incomplete protected results'
S=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
actual=json.loads((w/'SUMMARY.json').read_text())
assert actual['legal_count']==2000 and not actual['official_submission']
plan=Path('stage/ahc023-authentic2000-v1-plan')
P=json.loads((plan/'PLAN_PINS.json').read_text())
old=Path('run/auth-v1-old-metadata')
meta=Path('run/auth-v1-official-metadata')
for k,key in [('seeds.txt','seed_file'),('input.csv','input_metadata'),('result.csv','score_metadata'),('rank.json','rank_metadata')]:
    assert S(meta/k)==P[key][1],k
assert S(Path('pub/candidate_reroute_v1.cpp'))==P['candidate_source_sha256']
assert S(Path('run/candidate-reroute-v1'))==P['candidate_binary_sha256']
seeds=(meta/'seeds.txt').read_text().split()
fresh=set(Path('run/fresh64-v1/seeds.txt').read_text().split())
assert len(seeds)==len(set(seeds))==2000 and not (set(seeds)&fresh)
with (meta/'input.csv').open(encoding='utf-8-sig',newline='') as h:
    orig=[{k.lower():v for k,v in r.items()} for r in csv.DictReader(h)]
assert len(orig)==2000
prev={}
for f,blob,header in json.loads((plan/'PRIOR_GIT_BLOBS.json').read_text()):
    filename=old/Path(f).name
    b=filename.read_bytes()
    assert hashlib.sha1(f'blob {len(b)}\0'.encode()+b).hexdigest()==blob
    with filename.open(newline='') as h:
        t=csv.DictReader(h);assert ','.join(t.fieldnames)==header
        for row in t:
            key=Path(row['file']).stem
            assert key not in prev;prev[key]=row
assert len(prev)==2000
verify=Path('run/independent-authentic-v1-bfs').resolve()
subprocess.run(['g++','-std=gnu++23','src/verify_authentic_v1_independent.cpp','-o',verify],check=True,timeout=30)
res=subprocess.run([verify,w.resolve()],check=True,stdout=subprocess.PIPE,timeout=200,text=True)
counts={a:(int(b),int(c),int(d)) for ln in res.stdout.splitlines() for a,b,c,d in [ln.split()]}
assert len(counts)==2000
db=sqlite3.connect(':memory:')
db.executescript('create table nat(i int primary key,d int,raw text unique,old int,new int); create table official(handle text primary key,point int);')
with gzip.open(w/'all-rows.json.gz','rt') as h: receipts=json.load(h)
for i,seed in enumerate(seeds):
    f=f'{i:04}';case=w/'cases'/f;ini=w/'in'/(f+'.txt')
    nd=int(seed)%4+1
    x=counts[f];r=receipts[i];y=prev[f];z=orig[i]
    assert r['file']==f and int(r['seed'])==int(y['seed'])==int(z['seed'])==int(seed)
    assert r['d']==int(y['d'])==int(z['d'])==nd and x[2]==int(z['l'])==int(y['crop_area'])
    raw=S(ini)
    assert raw==y['input_sha256']==r['input_sha256']
    assert r['output_sha256']==S(case/'out.txt')
    score=int((case/'judge.txt').read_text().strip().removeprefix('Score = '))
    assert score==x[0]==r['official_score']==r['independent_score']==25*r['raw_area'] and x[1]==r['placed']
    oldscore=int(y['candidate']);assert oldscore==r['old_legal_score']
    assert r['valid'] and r['rc']==0 and not r['timed_kill'] and r['peak_rss_kib']<1048576 and r['wall_ms']<2000
    db.execute('insert into nat values(?,?,?,?,?)',(i,nd,raw,oldscore,score))
with (meta/'result.csv').open(newline='') as fh:
    rr=csv.reader(fh);assert next(rr)[0]=='raw'
    for row in rr:
        assert len(row)==2001
        scores=[int(x) for x in row[1:]]
        assert all(x<=1000000 for x in scores)
        db.execute('insert into official values(?,?)',(row[0],sum(s for s in scores if s>0)))
count,baseline,candidate,wins,ties,losses=db.execute(
'select count(*),sum(old),sum(new),sum(new>old),sum(new=old),sum(new<old) from nat').fetchone()
place=db.execute('select count(*)+1 from official where point > ?',(candidate,)).fetchone()[0]
tie=db.execute('select count(*) from official where point = ?',(candidate,)).fetchone()[0]
behind=db.execute('select count(*)+1 from official where point > ?',(baseline,)).fetchone()[0]
nr=db.execute('select count(*) from official').fetchone()[0]
champ,top=db.execute('select handle,point from official order by point desc limit 1').fetchone()
l=[(x['Place'],x['UserScreenName']) for x in json.loads((meta/'rank.json').read_text()) if x['Place']==1]
assert l==[(1,champ)] and nr==909 and top==P['official_leader']['total']
assert (count,baseline,candidate,wins,ties,losses,place,tie)==tuple(actual[k] for k in
('legal_count','old_sealed_score','official_score_total','wins','ties','losses','total_score_position_equivalent','other_tied_rows'))
d={item[0]:dict(cases=item[1],candidate=item[2],old=item[3]) for item in db.execute(
    'select d,count(*),sum(new),sum(old) from nat group by d order by d')}
assert list(d)==[1,2,3,4] and all(x['cases']==500 for x in d.values())
result=dict(method='separate GNU23 constructive grid replay and independent original-table SQL sum/order',
    case_count=count,scope='no solver rerun and no generation; no official submission',
    source= P['candidate_source_sha256'],binary=P['candidate_binary_sha256'],seed_hash=P['seed_file'][1],
    raw_inputs_rehashed=count,all_output_hashes=count,constructed_legal_tapes=count,
    previous=baseline,candidate=candidate,gain=candidate-baseline,wins=wins,ties=ties,losses=losses,
    position=place,old_position=behind,tied_other=tie,published_comparator_rows=nr,
    leader=champ,leader_points=top,leader_gap=top-candidate,by_d=d,
    original_input_metadata_sha=P['input_metadata'][1],results_sha=P['score_metadata'][1],
    independent_new_replay_source=S(Path('src/verify_authentic_v1_independent.cpp')))
recovery=w/'interruption-recovery'
if recovery.exists():
    proofs=[recovery/'RECOVERY.json',*sorted(recovery.glob('attempt-*/RECOVERY.json'))]
    assert 1<=len(proofs)<=3
    for i,proof in enumerate(proofs,1):
        record=json.loads(proof.read_text())
        interrupted=int(record['interrupted'])
        assert record['already_complete_untouched']==interrupted
        assert not (record['interrupted_case_has_measured_result'] or record['interrupted_case_has_output'])
        if i==1:
            assert interrupted==1726
            old=recovery/'case-1726-original-attempt'
        else:
            assert record['ordinal']==i
            old=proof.parent/'original-attempt'
        assert all(v['sha256']==S(old/k) and v['bytes']==(old/k).stat().st_size for k,v in record['quarantine_files'].items())
        assert receipts[interrupted]['input_sha256']==record['input_sha256']
    result['recovery_manifest_sha256']=[S(proof) for proof in proofs]
    result['interrupted_unmeasured_attempts']=len(proofs)
stage=Path('stage/ahc023-v1-authentic2000-independent')
stage.mkdir(exist_ok=False)
(stage/'VERIFIED.json').write_text(json.dumps(result,indent=2,sort_keys=True)+'\n')
for q in ('src/verify_authentic_v1_independent.cpp','src/audit_authentic_v1_after_complete.py','src/test_independent_authentic_v1_bfs.py'):
    src=Path(q);(stage/src.name).write_bytes(src.read_bytes())
(stage/'README.md').write_text('''# AHC023 independent authentic replay cross-check

The raw SHA of every original-input file was checked against the
immutable old case archive, published seed order and official
case metadata. The source here independently constructs legal
planting/harvest actions from each saved candidate stdout, without
executing that candidate or regenerating cases. Native judge
receipts are also checked. SQLite re-summed integer scores and
calculated positions against all 909 pinned published standings
rows. See VERIFIED.json for counts and original metadata pins.
No input contents, contest tapes or third-party submissions are
included. Score-equivalent place is not a live leaderboard entry.
''')
(stage/'SHA256SUMS').write_text(''.join(f'{S(p)}  {p.name}\n' for p in sorted(stage.iterdir())))
print(json.dumps(result,indent=2))
print(stage,S(stage/'SHA256SUMS'))
