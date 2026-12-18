"""Read-only provenance. No issuance, new input generation or solver calls."""
from pathlib import Path
import csv,gzip,hashlib,json
A=Path('stage/ahc023-exclusion-recovery-20261218')
F=Path('run/fresh64-v1')
W=Path('run/v1-authentic2000')
M=Path('run/auth-v1-official-metadata')
C=Path('stage/ahc023-composed-v3-archive40-dev2-final')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def parse(p):return json.loads(p.read_text())
def verify(folder):
    for row in (folder/'SHA256SUMS').read_text().splitlines():
        h,p=row.split('  ',1)
        assert sha(folder/p)==h,(folder,p)
    return sha(folder/'SHA256SUMS')
assert parse(C/'PREREGISTERED_ARCHIVE_GATE.json')['status']=='archive_gate_passed'
old_ids=set(map(int,gzip.open(A/'conservative-numeric-4976.txt.gz','rt').read().split()))
raw=set();norm=set()
for name in ['raw-original-proofs-3962.csv.gz','deterministic-existing-hashes.csv.gz','joint-original-hashes.csv','official-bundled-exclusion.csv']:
 z=A/name
 with (gzip.open(z,'rt') if z.suffix=='.gz' else z.open()) as f:
    for r in csv.DictReader(f):
        assert int(r['seed']) in old_ids
        raw.add(r['raw_sha256'])
        if r.get('whitespace_normalized_sha256'):norm.add(r['whitespace_normalized_sha256'])
assert (len(old_ids),len(raw),len(norm))==(4976,4808,1244)
v1=Path('stage/ahc023-fresh64-v1-outcome')
fresh=parse(F/'manifest.json')
v1ids={int(x['seed']) for x in fresh};v1raw={x['input_sha'] for x in fresh};v1norm={x['normalized_sha256'] for x in fresh}
assert (len(fresh),len(v1ids),len(v1raw),len(v1norm))==(64,64,64,64)
assert not(old_ids&v1ids or raw&v1raw or norm&v1norm)
official_ids=set(map(int,(M/'seeds.txt').read_text().split()))
official_raw=set(parse(W/'inputs.json')['raw_hashes'])
assert len(official_ids)==len(official_raw)==2000
assert official_ids<=old_ids and official_raw<=raw
assert not(official_ids&v1ids or official_raw&v1raw)
assert parse(Path('stage/ahc023-v1-authentic2000-independent/VERIFIED.json'))['raw_inputs_rehashed']==2000
final_ids=old_ids|v1ids|official_ids;final_raw=raw|v1raw|official_raw;final_norm=norm|v1norm
assert (len(final_ids),len(final_raw),len(final_norm))==(5040,4872,1308)
def arm(bin,src,*arg):
    return dict(argv=[bin,*arg],binary_sha256=sha(Path(bin)),source_path=src,source_sha256=sha(Path(src)))
arms={
'v3':arm('run/candidate-composed-v3','pub/candidate_composed_v3.cpp'),
'v1':arm('run/candidate-reroute-v1','pub/candidate_reroute_v1.cpp'),
'old_exact_cell':arm('run/hybrid-cell','src/integration_cell_joint.cpp','6'),
'old_connected':arm('run/integration-connected','src/integration_connected_phases.cpp','6'),
'old_v3_shadow':arm('run/integration-composed','src/integration_composed_calendar.cpp','8')
}
assert arms['v3']['source_sha256']=='61cf09be33440a938683012a0555984365b207d495b73d28886602b197515b12'
assert arms['v3']['binary_sha256']=='ee48cc74d9fecb6655be88faf01b60a4b7c88f4a0079a476a1fb305e00b975c4'
assert arms['v1']['source_sha256']=='b7d12bc2ffbbc2590e3af638794d9e76bf17bfa45e97a28c2d7edbdd8b550ba2'
assert arms['v1']['binary_sha256']=='eda2f555d3b4630bc5a8924f766284daebd9d568326df5944578c6c68c9c1163'
r={
 'state':'PREDECLARATION_ONLY_NOT_APPROVED_FOR_NEW_GENERATION',
 'candidate_arms':arms,'gxx_flags':['g++','-std=gnu++23'],'nominal_budget_ms':1700,
 'cpu':8,'lock_device_inode':[65040,1222241],'gate_population':64,'d_groups':{'1':16,'2':16,'3':16,'4':16},
 'known_registry':dict(numeric=len(final_ids),raw=len(final_raw),normalized_known=len(final_norm),
   old_numeric=len(old_ids),old_raw=len(raw),old_normalized=len(norm),v1_new_disjoint=64,
   formal_all_already_in_old_numeric=True,formal_all_already_in_old_raw=True,
   hard_legacy_registry_identity_proved=False,legacy_unverified_numeric_only_excluded=168),
 'archive40_evidence_manifest':verify(C),'raw_exclusion_manifest':verify(A),'v1_one_use_manifest':verify(v1),
 'fresh64_input_metadata_sha256':sha(F/'manifest.json'),'official_ordered_seeds_sha256':sha(M/'seeds.txt'),
 'official_input_hash_manifest_sha256':sha(W/'inputs.json'),
 'official_independent_checks_sha256':sha(Path('stage/ahc023-v1-authentic2000-independent/VERIFIED.json')),
 'gen_sha256':sha(Path('run/native/exact-target/release/gen')),'vis_sha256':sha(Path('run/native/exact-target/release/vis')),
 'independent_replay_sha256':sha(Path('src/replay.py')),
 'canonical_display_sha256':sha(Path('stage/ahc023-prospective-gate-plan/canonical_display.py')),
 'thresholds':dict(candidate_total_gain_over_case_max_at_least_per_mille=4,min_wins_case_max=42,
    no_negative_d_total=True,positive_excluding_largest_single_win=True,worst_loss_at_most_percent_of_case_max=1,
    cpu_memory_kib_exclusive=1048576,hard_wall_ms_exclusive=2000,ready_wall_ms_exclusive=1900,
    official_and_independent_legal_for_all_arms=True),
 'new_ids_issued':0,'new_inputs_generated':0,'protected_input_bodies_opened':0
}
print(json.dumps(r,sort_keys=True,indent=2))
