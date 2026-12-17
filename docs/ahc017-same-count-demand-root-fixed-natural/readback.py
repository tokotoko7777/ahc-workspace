#!/usr/bin/env python3
"""Recorded receipts only. No generation, solver subprocess or exact Dijkstra."""
from pathlib import Path
import sys,csv,argparse
R=Path(__file__).resolve().parent
sys.path.insert(0,str(R/'src'))
from stages import get,sha,canonical,ARMS
from pipeline import assert_chain,table,KEYS,BANDS
from metrics import evaluate,jsonable
def run():
    p=argparse.ArgumentParser();p.add_argument('--raw-root',type=Path);a=p.parse_args()
    w=R/'results';inputs=R/'selected-inputs'
    report=get(w/'RESULTS.json');chosen=get(w/'SELECTION.json')['chosen']
    whole=get(w/'ALL_PREDICTIONS_FROZEN.json')
    assert [x['index'] for x in chosen]==[0,1,4] and len(whole['data'])==3
    actual=0;meta=[]
    for x,pred in zip(chosen,whole['data'],strict=True):
        idx=x['index'];name=f'{idx:04d}';c=w/('case-'+name);d=c/'stages';f=inputs/(name+'.txt');snap=c/'snapshot.txt'
        assert sha(f)==x['input_sha'] and tuple(map(int,f.read_text().splitlines()[0].split()))==(x['N'],x['M'],x['D'],x['K'])
        assert_chain(f,snap,d,True)
        assert pred==dict(index=idx,phase_sha=sha(d/'PREDICTION_RECEIPT.json'))
        z=get(d/'TRUTH_RECEIPT.json')
        assert z['truth_sha']==sha(d/'truth.csv') and z['independent_truth_sha']==sha(c/'truth_independent.out')
        assert z['prediction_receipt_sha']==pred['phase_sha'] and z['global_pretruth_receipt']==sha(w/'ALL_PREDICTIONS_FROZEN.json')
        pu,tv,cv=(table(q) for q in (d/'predict.csv',d/'truth.csv',c/'truth_independent.out'))
        assert len(pu)==len(tv)==len(cv)==12
        for a0,b,k in zip(pu,tv,cv,strict=True):
            assert all(a0[j]==b[j]==k[j] for j in KEYS) and b['truth']==k['truth']
            if b['legal']=='1':assert sum(int(b[j]) for j in BANDS)==int(b['truth'])
            actual+=1
        meta.append((name,'natural' if idx<2 else 'capacity',x['N'],x['D'],d))
    assert actual==report['exact_delta_and_legal_matches']==36
    v=evaluate(meta)
    assert v.pop('would_advance_if_natural')==report['pass_predeclared_fixed_gate']==False
    v.pop('synthetic_qa_only')
    assert jsonable(v)==report['metrics']
    raw=0
    if a.raw_root:
        for line in (w/'raw-members.sha256').read_text().splitlines():
            m,f=line.split(maxsplit=1);assert sha(a.raw_root/f)==m;raw+=1
    print(canonical(dict(metadata_cases=[x[0] for x in meta],rank_and_guard_recomputed=True,
          matched=actual,candidate_not_adopted=True,raw_members_verified=raw)),end='')
if __name__=='__main__':run()
