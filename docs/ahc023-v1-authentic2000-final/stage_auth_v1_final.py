#!/usr/bin/env python3
"""Pack a completed authenticated replay. Never read a partial score."""
import argparse,csv,gzip,hashlib,io,json,shutil,statistics
from pathlib import Path

p=argparse.ArgumentParser();p.add_argument('--plan-only',action='store_true');a=p.parse_args()
if a.plan_only:
    print('final archive plan: requires SUMMARY plus all 2,000 native/independent case receipts, no partial input access')
    raise SystemExit(0)
work=Path('run/v1-authentic2000')
assert (work/'SUMMARY.json').is_file() and (work/'all-rows.json.gz').is_file(),'formal run incomplete; stop without reading any case results'
c=Path('stage/ahc023-authentic2000-v1-plan')
pins=json.loads((c/'PLAN_PINS.json').read_text())
s=json.loads((work/'SUMMARY.json').read_text())
array=json.loads(gzip.decompress((work/'all-rows.json.gz').read_bytes()))
manifest=json.loads((work/'inputs.json').read_text())
assert len(array)==s['legal_count']==pins['case_count']==2000
assert not s['official_submission']
S=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
for k,ref in [('seeds.txt','seed_file'),('input.csv','input_metadata'),('result.csv','score_metadata'),('rank.json','rank_metadata')]:
    assert S(Path('run/auth-v1-official-metadata')/k)==pins[ref][1]
keys=['file','seed','d','input_sha256','output_sha256','stderr_sha256','official_score',
      'independent_score','raw_area','old_legal_score','valid','early','placed','wall_ms',
      'cpu_ms','peak_rss_kib','rc','timed_kill','utc_started']
began=[]
for i,r in enumerate(array):
    assert r['file']==f'{i:04}' and r['valid'] and r['rc']==0 and not r['timed_kill']
    assert r['input_sha256']==manifest['raw_hashes'][i] and r['d']==r['seed']%4+1
    assert r['official_score']==r['independent_score']==25*r['raw_area']
    d=work/'cases'/r['file']
    raw=json.loads((d/'result.json').read_text());assert raw==r
    assert r['output_sha256']==S(d/'out.txt') and r['stderr_sha256']==S(d/'stderr.txt')
    r['utc_started']=json.loads((d/'started.json').read_text())['utc']
    began.append(r['utc_started'])
    assert r['wall_ms']<2000 and r['peak_rss_kib']<1024*1024
A=sum(x['official_score'] for x in array);B=sum(x['old_legal_score'] for x in array);D=[int(x['official_score'])-int(x['old_legal_score']) for x in array]
assert A==s['official_score_total'] and B==pins['older_score_sum']==s['old_sealed_score']
assert D and A-B==s['gain'] and not set(x['seed'] for x in array)&set(map(int,Path('run/fresh64-v1/seeds.txt').read_text().split()))
s['input_manifest_sha256']=S(work/'inputs.json')
s['frozen_source_sha256']=pins['candidate_source_sha256']
s['all_records_archive_unsharded_sha256']=S(work/'all-rows.json.gz')
s['start_utc_first_case']=min(began);s['start_utc_last_case']=max(began)
s['max_gain']=max(D);s['gain_without_max']=sum(D)-max(D)
s['d_score_delta']={d:sum(v for v,x in zip(D,array) if x['d']==d) for d in range(1,5)}
s['all_boards_distinct_sha']=len({x['input_sha256'] for x in array})
assert s['all_boards_distinct_sha']==2000
recovery=work/'interruption-recovery'
batch=Path('stage/ahc023-authentic2000-v1-batch-protocol')
records=[]
if recovery.exists():
    proofs=[recovery/'RECOVERY.json',*sorted(recovery.glob('attempt-*/RECOVERY.json'))]
    assert 1<=len(proofs)<=3
    for i,proof in enumerate(proofs,1):
        record=json.loads(proof.read_text())
        interrupted=int(record['interrupted'])
        assert record['already_complete_untouched']==interrupted
        assert record['candidate_binary_sha256']==pins['candidate_binary_sha256']
        assert not record['interrupted_case_has_measured_result'] and not record['interrupted_case_has_output']
        assert record['input_sha256']==array[interrupted]['input_sha256']
        assert record['original_started_utc']<began[interrupted]
        if i==1:
            assert interrupted==1726 and record['original_clock_log_sha256']==S(Path('run/auth-v1-compute.log'))
            q=recovery/'case-1726-original-attempt'
        else:
            assert record['ordinal']==i and record['prior_clock_log_sha256']==S(Path('run')/record['prior_clock_log'])
            q=proof.parent/'original-attempt'
        for n,v in record['quarantine_files'].items():
            assert S(q/n)==v['sha256'] and (q/n).stat().st_size==v['bytes']
        assert (q/'out.txt').stat().st_size==(q/'stderr.txt').stat().st_size==0
        records.append((proof,q,record))
    assert all(int(a[2]['interrupted'])<int(b[2]['interrupted']) for a,b in zip(records,records[1:]))
    s['environment_interrupted_unmeasured_attempts']=len(records)
    s['already_measured_cases_repeated']=0
    s['interruption_recovery_manifest_sha256']=[S(proof) for proof,_,_ in records]
if batch.exists():
    protocol=json.loads((batch/'BATCH_PROTOCOL.json').read_text())
    assert S(c/'formal_v1.py')==protocol['both_runner_hashes']['original']
    assert S(batch/'formal_v1_chunked.py')==protocol['both_runner_hashes']['bounded']
    assert S(batch/'BATCH_EXIT.diff')==protocol['diff_sha256']
    s['operational_bounded_runner_sha256']=protocol['both_runner_hashes']['bounded']
    s['operational_bounded_runner_diff_sha256']=protocol['diff_sha256']
claims={d:str(sum(int(x[k]) for x in array if x['d']==d)) for d in range(1,5) for k in ['official_score']}
if not s['new_readiness_guard']:
    verdict='All original cases were legal under the 2s hard limit, but the local 1.9s readiness margin did not pass.'
elif s['strictly_beats_official_first']:
    verdict='Strictly beats the original first-place total under the same case set and scoring; this is not an official AtCoder submission.'
elif s['first_total_tie']:
    verdict='Ties the original first-place total; not a strict improvement over first.'
else:
    verdict=f"Still {s['first_gap']:,} points below the original first."
dest=Path('stage/ahc023-v1-authentic2000-final')
dest.mkdir(exist_ok=False)
(dest/'SUMMARY.json').write_text(json.dumps(s,indent=2)+'\n')
for start in range(0,2000,100):
    b=io.StringIO(newline='')
    writer=csv.DictWriter(b,fieldnames=keys,lineterminator='\n',extrasaction='ignore')
    writer.writeheader();writer.writerows(array[start:start+100])
    q=dest/f'cases-{start//100:02}.csv.gz'
    q.write_bytes(gzip.compress(b.getvalue().encode(),mtime=0))
(dest/'input-hashes.json.gz').write_bytes(gzip.compress((work/'inputs.json').read_bytes(),mtime=0))
for n in ('PLAN_PINS.json','PRIOR_GIT_BLOBS.json','formal_v1.py'):
    shutil.copyfile(c/n,dest/n)
shutil.copyfile(Path(__file__),dest/Path(__file__).name)
csrc=Path('pub/candidate_reroute_v1.cpp')
assert S(csrc)==pins['candidate_source_sha256']
(dest/'candidate_reroute_v1.cpp.gz').write_bytes(gzip.compress(csrc.read_bytes(),mtime=0))
(dest/'REPRODUCE.md').write_text(f'''# Reproduce without posting to AtCoder

1. Candidate: decompress candidate_reroute_v1.cpp.gz, then run
   g++ -std=gnu++23 candidate_reroute_v1.cpp -o solver.
   No optimization switch is required: O3 is applied in source.
   Source SHA256: {pins['candidate_source_sha256']}.
   This recorded build's executable SHA256: {pins['candidate_binary_sha256']}.
2. Download the official tools ZIP linked from the [problem](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)
   and the published [complete seed list](https://img.atcoder.jp/ahc023/seeds.txt).
   Match ZIP/Cargo.lock and seed/tool hashes in PLAN_PINS.json; compile
   the official gen and vis from the supplied Cargo.lock (locked dependencies).
   Run the official generator in the signed seed order:
   gen --dir in seeds.txt
   Compare all raw SHA256 entries in input-hashes.json.gz before scoring.
3. For any input file, locally run ./solver < in/0000.txt > out.txt,
   then vis in/0000.txt out.txt. Neither command submits anything.
   For a full evaluation use all 2,000 files with one measured solver
   at a time and retain stdout, wall time, hard-limit and RSS.
   The scoring output is exact integer 25 × credited crop-days
   using D−S+1, not a float or a relative-score calculation.
4. Existing immutable receipts cases-00.csv.gz to cases-19.csv.gz
   contain both per-file old/new integers, input/output/stderr hashes,
   times and legality/independent scoring. Combine once in case order.
   Rank equivalent is 1+the number of public CSV users strictly
   exceeding that integer total. Keep the count tied at the same
   total; tie with historical first is not a strict win. The public
   CSV has case errors/non-positive entries at zero for aggregation;
   the final official ranking source metadata is pinned in the plan.
   The included one-use execution script intentionally retains its
   approval/receipt protections. Reading this record does not
   authorize repeating the original solver trials.
''')
between=recovery/'BETWEEN_1993.json'
if between.is_file():
    status=json.loads(between.read_text())
    assert status['completed']==1993 and status['no_started_case_after_1992'] and status['no_retry_of_existing_case']
    assert status['previous_empty_log_sha256']==S(Path('run/auth-v1-compute-batch-from1990.log'))
    shutil.copyfile(between,dest/'BETWEEN_CASES_CHECKPOINT.json')
logs=[Path('run/auth-v1-compute.log')]
if records:
    logs.append(Path('run/auth-v1-compute-resume.log'))
    for i,(proof,q,_) in enumerate(records,1):
        shutil.copyfile(proof,dest/f'INTERRUPTION_{i:02}_RECOVERY.json')
        shutil.copyfile(q/'started.json',dest/f'INTERRUPTION_{i:02}_STARTED.json')
    shutil.copyfile('src/recover_authentic_v1_interruption_once.py',dest/'recover_authentic_v1_interruption_once.py')
    if len(records)>1:shutil.copyfile('src/recover_authentic_v1_later_interruptions.py',dest/'recover_authentic_v1_later_interruptions.py')
if batch.exists():
    for n in ['formal_v1_chunked.py','BATCH_PROTOCOL.json','BATCH_EXIT.diff']:
        shutil.copyfile(batch/n,dest/n)
    shutil.copyfile('src/run_v1_clean_chunk.sh',dest/'run_v1_clean_chunk.sh')
    logs+=sorted(Path('run').glob('auth-v1-compute-batch-from*.log'))
clock=[]
for i,log in enumerate(logs,1):
    for l in log.read_text().splitlines():
        if l.startswith('{"legal_done"'):
            z=json.loads(l);assert set(z)=={'legal_done','wait_s','invocation_elapsed_s'}
            clock.append(dict(invocation=i,log=log.name,kind='progress',**z))
        elif l.startswith('{"status": "clean_batch_complete"'):
            z=json.loads(l);assert set(z)=={'status','legal_done','newly_saved','wait_s','invocation_elapsed_s'}
            clock.append(dict(invocation=i,log=log.name,kind='bounded_exit',**z))
assert clock and clock[-1]['legal_done']==2000
assert all(a['legal_done']<=b['legal_done'] for a,b in zip(clock,clock[1:]))
(dest/'PERFORMANCE_PROGRESS.json').write_text(json.dumps(clock,indent=2)+'\n')
(dest/'README.md').write_text(f"""# AHC023 frozen V1: exact authentic local replay

**{A:,}** on all 2,000 original inputs. Same-input prior frozen reference
**{B:,}**, gain **{A-B:+,}**, {s['wins']}W/{s['ties']}T/{s['losses']}L.
Score-position equivalent against 909 published historical rows:
**{s['total_score_position_equivalent']}** (other tied rows {s['other_tied_rows']}).
Original winner **{s['official_winner']} {s['first_total']:,}**.
{verdict}

The actual generated 2,000 inputs all matched the old immutable raw
file digest in official seed order and the published metadata. Full
native judge and independent Python work replay both authenticated
every candidate tape. Each score was an exact integer with no
rounding/division ambiguity for 100 months and 20×20 fields.
Historical benchmark times were on a separate machine and are not
claimed as speed changes. New maximum wall {s['maximum_wall_ms']:.4f} ms,
median {s['median_wall_ms']:.4f} ms, peak RSS {s['maximum_rss_kib']:,} KiB.
No code was tuned on these inputs, and no official submission was made.
{(str(len(records))+' executor interruptions affected only unfinished attempts with no stdout/stderr or timing receipts. They were quarantined and restarted under separate approval; completed cases were not rerun.' if records else '')}
{('The bounded copy only exits after a saved case and lock release at a predeclared 25-new-case maximum. See BATCH_EXIT.diff and BATCH_PROTOCOL.json. It does not change any timed solver calls.' if batch.exists() else '')}

[Official rules](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a),
[final rank metadata](https://atcoder.jp/contests/ahc023/results/json),
[official score table](https://img.atcoder.jp/ahc_standings/ahc023/result.csv).
The reproducible single-file source pins and score metadata archives
are in PLAN_PINS.json/PRIOR_GIT_BLOBS.json. Only score/timing/digest
rows and not raw genuine input bodies or output tapes are staged.
""")
with (dest/'SHA256SUMS').open('x') as f:
    for q in sorted(dest.iterdir()):
        if q.name!='SHA256SUMS':print(S(q),q.name,sep='  ',file=f)
print(dest,S(dest/'SHA256SUMS'))
print(json.dumps(s,indent=2))
