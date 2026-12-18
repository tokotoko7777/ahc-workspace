from pathlib import Path
import csv, hashlib, json, re, subprocess
here=Path.cwd()
native=here/'run/native/exact-target/release/gen'
stage=here/'pub'/'issued-hash-only'
meta=stage/'old-meta'
root=here/'run'/'issued-hash-only'
root.mkdir(exist_ok=False)
REF='8e9bc40db101e1d5e65415618a1518ecf0feb063'
sha=lambda b:hashlib.sha256(b).hexdigest()
assert sha(native.read_bytes())=='16252936a4829731293f78407b78dda4a3d21aea5104ee4a6d171fcb995fdc40'
# Proof references are exact Git cohort code, not inferred labels.
pools=[
 ('regraft','regraft-reverse/manifests/stress.json','6bebc71edc9f69571677884c5153059b1def6e5f',
  '02883c201659f31b1d7d7812d06ca9953d5d40ae',384,'20261216/ahc023/regraft-plant-inverse/1/stress/',True),
 ('twoid','two-id-harvest-batches/manifests/stress.json','c7d82d4154175eaef57f7fcd1f65294341fb48f2',
  'a36445934b188923c481aae94d6c919ff12ccedd',320,'20261216/ahc023/atomic-gates-and-harvest/1/stress/',True),
 ('aisle','two-id-harvest-batches/manifests/aisledev.json','747f2de143287c48e6c0c59bf37df5b7f90cf06d',
  'dbe1b568369e31e57f0ffbac690059d04f380813',120,'20261216/ahc023/aisle-confirm/2/',False),
]
global_ids=set(); check={}
all_rows=[]
# First validate ALL recorded slot mappings and spell out scope before any generation.
for key,p,gblob,srcblob,n,prefix,difficulty in pools:
    raw=(meta/(key+'.json')).read_bytes()
    assert hashlib.sha1((f'blob {len(raw)}\0').encode()+raw).hexdigest()==gblob
    ids=[]
    for i in range(n):
        v=int.from_bytes(hashlib.sha256((prefix+str(i)).encode()).digest()[:8],'big')
        if difficulty:v=(v&~3)|(i%4)
        assert v not in global_ids
        ids.append(v);global_ids.add(v)
    rows=json.loads(raw)
    assert len(rows)==(14 if key=='aisle' else 32)
    for q in rows:
        stem=q['file']
        assert len(stem)==4 and stem.isdecimal() and 0<=int(stem)<n
        assert int(q['seed'])==ids[int(stem)] and int(q['d'])==q['seed']%4+1
        assert re.fullmatch(r'[a-f0-9]{64}',q['input_sha'])
    q0={int(o['file']):o['input_sha'] for o in rows};assert len(q0)==len(rows)
    check[key]=(ids,q0)
    print('signed numeric pool',key,n,'archived',len(rows),'regen-only',n-len(rows),flush=True)
assert len(global_ids)==824
# No parsing beyond canonicalizing whitespace; nothing enters the solver, and
# no old or new score set is accessed by this command.
for key,p,gblob,srcblob,n,prefix,difficulty in pools:
    ids,q0=check[key]
    b=''.join(str(x)+'\n' for x in ids).encode()
    d=root/key;d.mkdir()
    (d/'same-already-issued-seeds.txt').write_bytes(b)
    cmd=[native,'--dir',d/'in',d/'same-already-issued-seeds.txt']
    subprocess.run(cmd,check=True)
    for i,v in enumerate(ids):
        raw=(d/'in'/f'{i:04}.txt').read_bytes()
        digest=sha(raw);match=(i in q0)
        if match:assert digest==q0[i],(key,i,digest,q0[i])
        all_rows.append(dict(pool=key,slot=i,seed=v,d=v%4+1,raw_sha256=digest,
            whitespace_normalized_sha256=sha(b' '.join(raw.split())+b'\n'),
            evidence=('archived-raw-match' if match else 'deterministic-regen-only'),
            prior_manifest_git_sha=gblob, prior_seed_script_git_sha=srcblob,
            cohort_seedfile_sha256=sha(b)))
attrs=list(all_rows[0])
assert len(all_rows)==824 and sum(r['evidence']=='archived-raw-match' for r in all_rows)==78
with (stage/'raw-hashes.csv').open('x',newline='') as w:
    out=csv.DictWriter(w,attrs,lineterminator='\n')
    out.writeheader();out.writerows(all_rows)
r=dict(total_known_issued_regenerated=824,archived_byte_sha_overlap=78,regen_raw_without_original_hash=746,
  unique_raw_sha_within_these= len(set(r['raw_sha256'] for r in all_rows)),
  unique_normal_sha_within_these= len(set(r['whitespace_normalized_sha256'] for r in all_rows)),
  new_seed_issued=0, solver_started=0, scorer_started=0, known_numeric_registry_full=False)
(stage/'summary.json').write_text(json.dumps(r,indent=2)+'\n')
print(r)
