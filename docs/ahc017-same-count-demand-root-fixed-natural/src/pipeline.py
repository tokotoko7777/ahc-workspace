#!/usr/bin/env python3
"""Root receipt -> tape receipt -> frozen prediction -> identity-checked truth."""
import csv,subprocess,sys
from pathlib import Path
from stages import sha,load_graph,snapshot,freeze_roots,fixed_tape,put,get,ARMS
KEYS=('id','a','b','layer','d0','d1','legal')
BANDS=('near_noncut','near_cut','mid_noncut','mid_cut','far_noncut','far_cut')

def table(p):
    with p.open(newline='') as f:return list(csv.DictReader(f))

def exec_probe(probe,mode,inp,snap,out):
    cmd=[probe,mode,inp,snap,out/'tape.txt']
    if mode=='predict':cmd.append(out/'roots.txt')
    with (out/(mode+'.csv')).open('xb') as stdout,(out/(mode+'.work.txt')).open('xb') as stderr:
        # No elapsed-vs-quality timing data. Do not retry a failing computation.
        subprocess.run(cmd,check=True,stdout=stdout,stderr=stderr)

def assert_chain(inp,snap,out,expect_predictions=False):
    r=get(out/'ROOT_RECEIPT.json');t=get(out/'TAPE_RECEIPT.json')
    assert r['input_sha']==t['input_sha']==sha(inp) and r['snapshot_sha']==t['snapshot_sha']==sha(snap)
    assert r['roots_sha']==t['roots_sha']==sha(out/'roots.json')
    assert r['root_table_sha']==t['root_table_sha']==sha(out/'roots.txt')
    assert t['tape_sha']==sha(out/'tape.json') and t['tape_table_sha']==sha(out/'tape.txt')
    assert get(out/'tape.json')['receipt_sha']==sha(out/'ROOT_RECEIPT.json')
    if expect_predictions:
        a=get(out/'PREDICTION_RECEIPT.json')
        assert a['root_receipt_sha']==sha(out/'ROOT_RECEIPT.json') and a['tape_receipt_sha']==sha(out/'TAPE_RECEIPT.json')
        assert a['prediction_sha']==sha(out/'predict.csv') and a['prediction_work_sha']==sha(out/'predict.work.txt')
        assert a['truth_executed']==False
        assert len(a['probe_binary_sha'])==64

def record_score(probe,inp,snap,out):
    assert_chain(inp,snap,out)
    assert not (out/'truth.csv').exists()
    exec_probe(probe,'predict',inp,snap,out)
    pred=table(out/'predict.csv');assert len(pred)==12
    put(out/'PREDICTION_RECEIPT.json',dict(prediction_sha=sha(out/'predict.csv'),
      prediction_work_sha=sha(out/'predict.work.txt'),
      root_receipt_sha=sha(out/'ROOT_RECEIPT.json'),tape_receipt_sha=sha(out/'TAPE_RECEIPT.json'),
      probe_binary_sha=sha(probe),truth_executed=False))
    assert_chain(inp,snap,out,True)
    assert get(out/'PREDICTION_RECEIPT.json')['probe_binary_sha']==sha(probe)
    exec_probe(probe,'truth',inp,snap,out)
    truth=table(out/'truth.csv');assert len(truth)==12
    for a,b,e in zip(pred,truth,get(out/'tape.json')['candidates'],strict=True):
        assert all(a[k]==b[k] for k in KEYS) and all(int(a[k])==e[k] for k in ('id','a','b'))
        if b['legal']=='1':
            assert all(a[k]!='' for k in ARMS)
            assert sum(int(b[k]) for k in BANDS)==int(b['truth'])
        else:assert all(a[k]=='' for k in ARMS) and b['truth']==''
    assert_chain(inp,snap,out,True)
    put(out/'TRUTH_RECEIPT.json',dict(prediction_receipt_sha=sha(out/'PREDICTION_RECEIPT.json'),
       truth_sha=sha(out/'truth.csv'),truth_work_sha=sha(out/'truth.work.txt'),only_same_fixed_tape=True))

def full_synthetic(probe,inp,snap,out):
    g=load_graph(inp)
    assert g.n<500,'current stage limited to synthetic'
    snapshot(snap,g)
    out.mkdir()
    freeze_roots(inp,snap,out)
    fixed_tape(inp,snap,out/'ROOT_RECEIPT.json',out)
    record_score(probe,inp,snap,out)
