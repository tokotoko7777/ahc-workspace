from collections import Counter
from pathlib import Path
import csv, gzip, hashlib, json
root=Path(__file__).resolve().parent
gzip_path=lambda path: gzip.open(root/path,'rt')
def records(p):
    return list(csv.DictReader(gzip_path(p) if str(p).endswith('.gz') else (root/p).open()))
def idx(rows,label):
    m={x['seed']:x for x in rows};assert len(m)==len(rows),(label,'duplicate seed')
    assert len({x['raw_sha256'] for x in rows})==len(rows),(label,'duplicate raw')
    return m
expected=json.loads((root/'EXPECTED.json').read_text())
old_ids=set(gzip_path('known-numeric-4876.txt.gz').read().split());assert len(old_ids)==4876
raw=idx(records('raw-original-proofs-3962.csv.gz'),'old raw')
r=idx(records('deterministic-existing-hashes.csv.gz'),'regen')
j=idx(records('joint-original-hashes.csv'),'joint')
b=idx(records('official-bundled-exclusion.csv'),'bundle')
assert len(raw)==3962 and len(r)==824 and len(j)==320 and len(b)==100
assert set(j)<=set(raw) and set(r)<=old_ids and not (set(b)&old_ids)
assert set(b)=={str(i) for i in range(100)}
assert all(raw[k]['raw_sha256']==v['raw_sha256'] for k,v in j.items())
assert {k for k,v in r.items() if v['evidence']=='archived-raw-match'}==set(r)&set(raw)
assert len(set(r)&set(raw))==78
assert all(raw[k]['raw_sha256']==r[k]['raw_sha256'] for k in set(r)&set(raw))
full=dict(raw);full.update(r)
assert len(full)==4708 and set(full)<=old_ids
assert len(set(x['raw_sha256'] for x in full.values()))==4708
ex=dict(full);ex.update(b)
assert len(set(x['raw_sha256'] for x in ex.values()))==4808
assert len(set(old_ids)-set(full))==168
union=old_ids|set(b)
assert len(union)==4976
assert set(gzip_path('conservative-numeric-4976.txt.gz').read().split())==union
assert all(str(int(x))==x and 0<=int(x)<1<<64 for x in union)
known_norm={v['whitespace_normalized_sha256'] for tables in (r,j,b) for v in tables.values()}
assert len(known_norm)==1244 # 824+320+100, mutually disjoint physically
print(json.dumps(dict(
 reconstructed_old_numeric=4876, old_original_raw_proofs=3962,
 known_issued_same_gen_additional=746, known_measured_or_generated=4708,
 known_recovered_numeric_without_raw=168, historical_discrepancy_before_bundle=100,
 official_bundled_protective_numeric=100, conservative_numeric_exclusion=4976,
 conservative_raw_exclusion=4808, computed_normalized_distinct=1244,
 historical_exact_registry_identity='unverified', exact_prior_268_numeric_only_identity='unverified',
 new_seed_or_scoring=0
),indent=2))
