from collections import Counter
from pathlib import Path
import csv,json,hashlib,re
p=Path(__file__).resolve().parents[1]
ld=p/'run';pub=p/'pub'
if not pub.is_dir():
    pub=Path(__file__).resolve().parent;ld=pub/'cohorts'
def digest(x):return hashlib.sha256(x.read_bytes()).hexdigest()
assert digest(pub/'candidate_reroute_v1.cpp')=='b7d12bc2ffbbc2590e3af638794d9e76bf17bfa45e97a28c2d7edbdd8b550ba2'
data={};all_sum=Counter();all_diffs=[];numeric=[];hashes=[]
for role in ['dev3','dev2']:
    rows=json.loads((ld/role/'manifest.json').read_text())
    strong=('full','graph-lazy','longtail')
    by_case={r['file']:{} for r in rows}
    meta={r['file']:r for r in rows}
    require=set(strong)|{'candidate'}
    assert len(by_case)==24
    actual=0;times=[];candidate_times=[]
    for r in csv.DictReader((pub/f'reroute-gate-{role}.csv').open()):
        j=r['file']; source=meta[j]; a=r['arm']
        assert r['valid']=='1' and r['role']==role and a not in by_case[j]
        assert r['seed']==str(source['seed']) and r['inp_sha256']==source['input_sha'] and int(r['d'])==source['d']
        assert re.fullmatch('[0-9a-f]{64}',r['out_sha256'])
        assert int(r['score'])==int(r['area'])*25
        wall=float(r['wall_ms']);assert wall<1900
        times.append(wall);actual+=1
        if a=='candidate':candidate_times.append(wall)
        by_case[j][a]=int(r['score'])
    assert actual==96
    sums=Counter();dif=[];by_d=Counter()
    for j,r in by_case.items():
        assert set(r)==require
        sums.update(r)
        env=max(r[a] for a in strong)
        sums['strong_case_envelope']+=env
        delta=r['candidate']-env
        by_d[str(meta[j]['d'])]+=delta;dif.append(delta)
    assert 400*sums['candidate']>=401*sums['strong_case_envelope']
    assert sum(dif)-max(dif)>0 and sum(x>0 for x in dif)>=15
    all_sum.update(sums);all_diffs.extend(dif)
    numeric.append({r['seed'] for r in rows});hashes.append({r['input_sha'] for r in rows})
    assert len(numeric[-1])==len(hashes[-1])==24
    data[role]=dict(cases=24,arms=4,scorer_and_independent_rows=actual,sums=dict(sums),diff=sum(dif),
        fraction=sum(dif)/sums['strong_case_envelope'],by_d_delta=dict(by_d),
        wins=sum(x>0 for x in dif),ties=sum(x==0 for x in dif),losses=sum(x<0 for x in dif),
        worst_margin=min(dif),largest_gain=max(dif),gain_excluding_largest=sum(dif)-max(dif),
        max_candidate_ms=max(candidate_times),max_all_arm_ms=max(times),
        results_sha256=digest(pub/f'reroute-gate-{role}.csv'),manifest_sha256=digest(ld/role/'manifest.json'))
assert not(numeric[0]&numeric[1]) and not(hashes[0]&hashes[1])
data['combined']=dict(sums=dict(all_sum),cases=48,lawful_native_vis_and_independent=192,
    seed_overlap=0,raw_sha_overlap=0,worst_margin=min(all_diffs),
    wins=sum(x>0 for x in all_diffs),ties=sum(x==0 for x in all_diffs),losses=sum(x<0 for x in all_diffs),
    diff=sum(all_diffs),fraction=sum(all_diffs)/all_sum['strong_case_envelope'],
    largest_gain=max(all_diffs),gain_excluding_largest=sum(all_diffs)-max(all_diffs),
    max_candidate_ms=max(data[r]['max_candidate_ms'] for r in ['dev3','dev2']),
    max_all_arm_ms=max(data[r]['max_all_arm_ms'] for r in ['dev3','dev2']),main_changed=False,
    status='development only, no unused cohort, formal run or rank change')
print(json.dumps(data,indent=2,sort_keys=True))
