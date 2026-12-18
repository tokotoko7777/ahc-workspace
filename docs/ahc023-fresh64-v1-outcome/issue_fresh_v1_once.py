"""Run only behind the explicit single-cohort approval and sealed freeze."""
import csv,gzip,hashlib,importlib.util,json,re,subprocess
from datetime import datetime,timezone
from pathlib import Path
p=Path.cwd()
stage=p/'stage/ahc023-fresh64-v1-freeze'
audit=p/'stage/ahc023-exclusion-recovery-20261218'
plan=p/'stage/ahc023-prospective-gate-plan'
dst=p/'run/fresh64-v1'
freeze_path=stage/'FROZEN.json'
sha=lambda b:hashlib.sha256(b).hexdigest()
freeze_digest=sha(freeze_path.read_bytes())
assert freeze_digest=='c43c38751a7d7a5a8875b40a285bb85faab66d294754b1285baa89615f77006e'
F=json.loads(freeze_path.read_text())
assert len(F['code'])==4
assert F['code']['candidate']['source_sha256']=='b7d12bc2ffbbc2590e3af638794d9e76bf17bfa45e97a28c2d7edbdd8b550ba2'
# Recheck pins immediately before computing the new numbers.
for a,q in F['code'].items():
    assert sha((p/q['source']).read_bytes())==q['source_sha256']
    assert sha((p/q['binary']).read_bytes())==q['binary_sha256']
for t,v in F['tools'].items():assert sha((p/v['path']).read_bytes())==v['sha256']
assert sha((audit/'SHA256SUMS').read_bytes())==F['exclusion_manifest_sha256']
assert sha((plan/'SHA256SUMS').read_bytes())==F['preregistration_manifest_sha256']
assert sha((plan/'canonical_display.py').read_bytes())==F['canonical_display_sha256']
for folder in [audit,plan]:
    subprocess.run(['sha256sum','-c','SHA256SUMS'],cwd=folder,check=True,stdout=subprocess.DEVNULL)
sc=importlib.util.spec_from_file_location('canonical_display',plan/'canonical_display.py')
canon=importlib.util.module_from_spec(sc);sc.loader.exec_module(canon)
exclude=set(map(int,gzip.open(audit/'conservative-numeric-4976.txt.gz','rt').read().split()))
assert len(exclude)==4976 and set(range(100))<=exclude
old_raw=set();old_norm=set()
for f in ('raw-original-proofs-3962.csv.gz','deterministic-existing-hashes.csv.gz','joint-original-hashes.csv','official-bundled-exclusion.csv'):
    file=audit/f
    with (gzip.open(file,'rt') if f.endswith('.gz') else file.open()) as x:
        for row in csv.DictReader(x):
            assert int(row['seed']) in exclude and re.fullmatch('[a-f0-9]{64}',row['raw_sha256'])
            old_raw.add(row['raw_sha256'])
            if 'whitespace_normalized_sha256' in row:
                h=row['whitespace_normalized_sha256'];assert re.fullmatch('[a-f0-9]{64}',h)
                old_norm.add(h)
assert len(old_raw)==4808 and len(old_norm)==1244
assert not dst.exists()
ids=[]
for i in range(16):
    for d in range(1,5):
        atom=f'2026-12-18/AHC023/primal-phase-calendar/fresh-v1/{d}/{i}'.encode('ascii')
        v=int.from_bytes(hashlib.sha256(atom).digest()[:8],'big')
        ids.append((v&~3)|(d-1))
assert len(ids)==len(set(ids))==64
assert not(set(ids)&exclude)
dst.mkdir(exist_ok=False)
num=''.join(str(i)+'\n' for i in ids)
sf=dst/'seeds.txt'
sf.write_text(num)
state=dict(utc_issued=datetime.now(timezone.utc).isoformat(),freeze_sha256=freeze_digest,
    seed_file_sha256=sha(num.encode()),intended=64,
    seed_index_order='index0..15 outer and d1..4 inner',
    numeric_exclusion_count=len(exclude),numeric_exclusion_matches=0,
    raw_exclusion_count=len(old_raw),normalized_exclusion_count=len(old_norm),
    original_historical_registry_exact=False, phase='issued_before_generation')
(dst/'status.json').write_text(json.dumps(state,indent=2)+'\n')
gen=p/F['tools']['gen']['path']
g=subprocess.run([gen,'--dir',dst/'in',sf],capture_output=True,check=False)
if g.returncode!=0:
    (dst/'GENERATOR_FAILURE.txt').write_bytes(g.stdout+g.stderr)
    state.update(phase='stop_gen_failed',generator_returncode=g.returncode)
    (dst/'status.json').write_text(json.dumps(state,indent=2)+'\n');raise SystemExit(1)
bad=[];raw_seen=set();norm_seen=set();manifest=[]
assert len(list((dst/'in').glob('*.txt')))==64
for k,s in enumerate(ids):
    name=f'{k:04}'
    b=(dst/'in'/(name+'.txt')).read_bytes()
    dig=sha(b);ndig=sha(canon.normalize(b))
    if canon.canonical(b)!=b:bad.append((name,'noncanonical'))
    if dig in old_raw or dig in raw_seen:bad.append((name,'repeat raw'))
    if ndig in old_norm or ndig in norm_seen:bad.append((name,'repeat normalized'))
    raw_seen.add(dig);norm_seen.add(ndig)
    # Leave analyzable layout and demand strata blinded before the execution.
    manifest.append(dict(file=name,seed=s,d=s%4+1,supply=None,input_sha=dig,normalized_sha256=ndig))
text=json.dumps(manifest,indent=2)+'\n'
(dst/'manifest.json').write_text(text)
state.update(phase='blocked_after_issuance' if bad else 'ready_for_one_gate',
    gated_manifest_sha256=sha(text.encode()),generated=64,invalid_raw_or_normalized=bad,
    unique_raw_within_new=len(raw_seen),unique_normalized_within_new=len(norm_seen),
    comparisons_run=0,official_input_opened=0)
(dst/'status.json').write_text(json.dumps(state,indent=2)+'\n')
print(json.dumps(state,indent=2))
if bad:raise SystemExit(2)
