#!/usr/bin/env python3
"""Check the frozen generated-case gate, without opening any historical scores or inputs."""
import csv,hashlib,json,math,statistics,sys
from pathlib import Path
held,stress,fixed,out=map(Path,sys.argv[1:])
def load(f,n):
    data={}
    for r in csv.DictReader(f.open()):
        assert r['disconnected']=='0'
        assert 0<float(r['wall'])<5.65
        assert int(r['score'])>0
        cell=data.setdefault(r['arm'],{})
        assert r['file'] not in cell
        cell[r['file']]=r
    assert {'old','strong','candidate'}<=set(data)<={'old','strong','restart','narrow','candidate'} and all(len(d)==n for d in data.values())
    assert all(set(d)==set(data['old']) for d in data.values())
    for k in data['old']:
        seq=[data[a][k] for a in data]
        assert len({r['input_sha'] for r in seq})==1 and len({r['seed'] for r in seq})==1
    def compare(ref):
        a=[data['candidate'][k] for k in sorted(data['candidate'])]
        b=[data[ref][k] for k in sorted(data[ref])]
        actual=[int(q['score']) for q in a];base=[int(q['score']) for q in b]
        dif=[q-r for q,r in zip(actual,base,strict=True)]
        ratio=[q/r for q,r in zip(actual,base,strict=True)]
        return dict(n=n,candidate=sum(actual),control=sum(base),wins=sum(k<0 for k in dif),ties=dif.count(0),
                    losses=sum(k>0 for k in dif),worst_ratio=max(ratio),best_delta=min(dif),worst_delta=max(dif),
                    drop_largest=sum(dif)-min(0,min(dif)),geo=math.exp(statistics.mean(map(math.log,ratio))),
                    max_wall=max(float(v['wall']) for v in a),all_dual_scorer_match_and_connected=True)
    return {r:compare(r) for r in data if r!='candidate'},{r['seed'] for r in data['old'].values()}
h,ids_h=load(held,36);s,ids_s=load(stress,24)
assert not ids_h.intersection(ids_s)
ctrl_h=min((x for x in ('old','strong','restart') if x in h),key=lambda x:h[x]['control'])
ctrl_s=min((x for x in ('old','strong','restart') if x in s),key=lambda x:s[x]['control'])
k=h[ctrl_h];t=s[ctrl_s]
gate=dict(absolute_at_least_one_percent=k['candidate']*100<=k['control']*99,
          broad_pairs=k['wins']>k['losses'] and k['geo']<1,
          not_just_best=k['drop_largest']<0,
          stress_no_material_loss=t['candidate']*1000<=t['control']*1005 and t['worst_ratio']<=1.05)
if 'narrow' in h:
    q=h['narrow']
    gate['wide_transfers_beyond_narrow']=q['candidate']<q['control'] and q['geo']<1 and q['drop_largest']<0
result=dict(passed=all(gate.values()),rules=gate,held_control=ctrl_h,stress_control=ctrl_s,held=h,stress=s,source_build_manifest_sha=hashlib.sha256(fixed.read_bytes()).hexdigest(),
            held_csv_sha=hashlib.sha256(held.read_bytes()).hexdigest(),stress_csv_sha=hashlib.sha256(stress.read_bytes()).hexdigest())
out.write_text(json.dumps(result,indent=2)+'\n')
print(out.read_text())
