"""Check and package the single frozen v1 fresh64 benchmark; does not generate."""
from pathlib import Path
import csv,gzip,hashlib,json,math,re,shutil
from datetime import datetime,timezone
from statistics import median
r=Path('run/fresh64-v1')
freeze=Path('stage/ahc023-fresh64-v1-freeze/FROZEN.json')
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
f=json.loads(freeze.read_text())
s=json.loads((r/'status.json').read_text())
receipt=json.loads((r/'bench.started.json').read_text())
assert f['thresholds']['relative_gain_min']==.008 and f['thresholds']['minimum_wins']==39
assert s['freeze_sha256']==receipt['freeze_sha256']==sha(freeze)=='c43c38751a7d7a5a8875b40a285bb85faab66d294754b1285baa89615f77006e'
assert s['phase']=='ready_for_one_gate' and s['generated']==64 and s['official_input_opened']==0
assert s['numeric_exclusion_matches']==0 and s['invalid_raw_or_normalized']==[]
assert s['unique_raw_within_new']==s['unique_normalized_within_new']==64
assert s['gated_manifest_sha256']==sha(r/'manifest.json')
assert s['seed_file_sha256']==sha(r/'seeds.txt')
assert receipt['no_retry'] is True
assert datetime.fromisoformat(s['utc_issued'])<datetime.fromisoformat(receipt['utc_started'])
assert (r/'bench.exit').is_file(), 'do not read partially finished benchmark'
assert (r/'bench.exit').read_text().strip()=='0', 'benchmark failed: preserve without substitution'
assert len((r/'bench.log').read_text().splitlines())==65
assert 'matched case lock 1222241 judge vis' in (r/'bench.log').read_text()
q={x['file']:x for x in json.loads((r/'manifest.json').read_text())}
assert len(q)==64 and list(q)==[f'{i:04}' for i in range(64)]
x={}
D=Path('pub/fresh64-v1.csv')
for z in csv.DictReader(D.open()):
    a=z['arm']; k=z['file']; h=q[k]
    assert z['role']=='fresh64-v1' and a in f['code'] and z['valid']=='1'
    assert (int(z['d']),int(z['seed']),z['inp_sha256'])==(h['d'],h['seed'],h['input_sha'])
    assert h['d']==(h['seed']%4)+1 and z['supply']==''
    assert re.fullmatch('[a-f0-9]{64}',z['out_sha256'])
    assert math.isfinite(float(z['wall_ms'])) and 0<float(z['wall_ms'])<2000
    assert int(z['score'])==25*int(z['area'])
    group=x.setdefault(k,{})
    assert a not in group
    group[a]=z
assert set(x)==set(q)
arms=list(f['code'])
cases=[]
for k,g in sorted(x.items()):
    assert set(g)==set(arms)
    old=max(int(g[a]['score']) for a in g if a!='candidate')
    point=int(g['candidate']['score'])
    cases.append({'file':k,'d':q[k]['d'],'old_best':old,'candidate':point,'gain':point-old})
assert sum(1 for t in cases if t['d']==1)==sum(1 for t in cases if t['d']==2)==sum(1 for t in cases if t['d']==3)==sum(1 for t in cases if t['d']==4)==16
o=sum(z['old_best'] for z in cases); n=sum(z['candidate'] for z in cases)
delta=n-o; gains=[z['gain'] for z in cases]
d_net={}
for d in range(1,5):
    p=[z for z in cases if z['d']==d]
    d_net[d]={'old':sum(t['old_best'] for t in p),'candidate':sum(t['candidate'] for t in p),'delta':sum(t['gain'] for t in p),
        'wins':sum(t['gain']>0 for t in p),'losses':sum(t['gain']<0 for t in p)}
by_arm={}
for a in arms:
    g=[p[a] for p in x.values()]
    by_arm[a]=dict(sum_score=sum(int(z['score']) for z in g),maximum_wall_ms=max(float(z['wall_ms']) for z in g),median_wall_ms=median(float(z['wall_ms']) for z in g),median_cpu_ms=median(float(z['cpu_ms']) for z in g))
criteria=dict(integer_gate_1000v_ge_1008baseline=1000*n>=1008*o,
              wins_at_least_39=sum(d>0 for d in gains)>=39,
              delta_without_best_gain_positive=delta-max(gains)>0,
              all_four_d_subtotals_nonnegative=all(z['delta']>=0 for z in d_net.values()),
              all_256_official_and_independent_legal=len(x)==64 and all(len(g)==4 for g in x.values()),
              all_arms_maximum_lt_1900ms=all(z['maximum_wall_ms']<1900 for z in by_arm.values()))
report=dict(status='one_time_gate_passed' if all(criteria.values()) else 'one_time_gate_failed',
  caveat='prospective local absolute gate only; not original standings or formal approval; no tuning from this cohort',
  original_registry_exact=False,formal_2000_opened=False,size=len(x),old_per_case_envelope=o,candidate=n,delta=delta,pct_gain=delta/o*100,
  wins=sum(d>0 for d in gains),ties=sum(d==0 for d in gains),losses=sum(d<0 for d in gains),min_delta=min(gains),
  maximum_loss=max(0,-min(gains)),max_delta=max(gains),without_max_gain=delta-max(gains),
  n_bundled_inputs_read_for_scoring=0,by_d=d_net,by_arm=by_arm,criteria=criteria,
  fresh_manifest_sha=sha(r/'manifest.json'),fresh_seeds_sha=sha(r/'seeds.txt'),raw_csv_sha=sha(D),
  freezes=sha(freeze),time_finished_catalogued_utc=datetime.now(timezone.utc).isoformat())
dest=Path('stage/ahc023-fresh64-v1-outcome'); dest.mkdir(exist_ok=False)
def cp(infile,n=None):shutil.copyfile(infile,dest/(n or infile.name))
for a in ('status.json','bench.started.json','bench.exit','seeds.txt'):cp(r/a)
cp(freeze)
cp(Path(__file__))
cp(Path('src/issue_fresh_v1_once.py'))
cp(Path('src/bench_focus_fair.py'))
cp(Path('src/replay.py'))
for a,destination_name in [(D,'case-scores.csv.gz'),(r/'manifest.json','case-input-hashes.json.gz'),(r/'bench.log','bench-score-log.txt.gz')]:
  (dest/destination_name).write_bytes(gzip.compress(a.read_bytes(),mtime=0))
(dest/'SUMMARY.json').write_text(json.dumps(report,indent=2)+'\n')
(dest/'README.md').write_text(f"""# AHC023 v1: single prospective local gate

The preregistered gate {report['status']}: frozen phase-calendar reroute V1
**{n:,}** vs per-case maximum of three earlier implementations **{o:,}**
over **64** natural official-generator cases. Gain **{delta:+,}**
(**{report['pct_gain']:+.4f}%**), {report['wins']}W/{report['ties']}T/{report['losses']}L;
without the single largest gain **{report['without_max_gain']:+,}**.
All 256 outputs scored identically with the native Rust visualizer and
independent replay. Largest wall time {max(q['maximum_wall_ms'] for q in by_arm.values()):.4f} ms.
Per-d counts and integer criteria: [SUMMARY.json](SUMMARY.json).

This is an absolute-score local screen, not an AtCoder submission or
rank claim. The protected 2,000 inputs were never opened. The exact
historical count of excluded reserved batches cannot be authenticated:
there are 4,708 known issued/scored IDs plus 100 known official-bundled
IDs, with 4,976 conservative numeric reservations and 4,808 raw hashes.
Only the frozen v1 may use these 64 inputs, once; never tune from this
cohort. It was generated as one fixed cohort, with no replacements.
Reference candidate & original solver source paths/pins: [FROZEN.json](FROZEN.json).
Actual one-time command: [bench.started.json](bench.started.json).
Input / output hashes and times appear in the compressed CSV and JSON;
new raw inputs/tapes are intentionally not copied into the Git packet.
Python dependencies: stdlib. Candidate and controls compile with only
g++ -std=gnu++23; optimization is in the translation unit.
""")
with (dest/'SHA256SUMS').open('x') as f:
    for x in sorted(dest.iterdir()):
        if x.name!='SHA256SUMS':print(sha(x),x.name,sep='  ',file=f)
print(json.dumps(report,indent=2))
