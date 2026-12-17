#!/usr/bin/env python3
"""Verify stored allocation certificates, unchanged input/tape, and official receipts."""
import argparse,csv,hashlib,json,re
from pathlib import Path
P=Path(__file__).resolve().parent
def j(f):return json.loads(f.read_bytes())
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser();p.add_argument('--raw-root',type=Path);x=p.parse_args()
    d=P/'results';q=P/'data';z=j(d/'summary.json')
    assert z['official_scored']==7 and not any(z[k] for k in ('new_gen','formal_run','submission','performance_timing','late_candidate_selection'))
    with (q/'correspondence.csv').open() as f:cross={r['case']:r for r in csv.DictReader(f)}
    receipts=[]
    for a in [*z['synthetic'],*z['known']]:
        n=a.get('name') or a['case'];v=d/n
        endpoint=j(v/'official.json');err=(v/'vis.stdout').read_bytes()
        score0=a['score' if 'name' in a else 'absolute']
        assert sha(v/'vis.stdout')==endpoint['judge_stdout_sha']
        assert endpoint['returncode']==0 and score0==endpoint['score']==endpoint['expected']==int(re.fullmatch(rb'Score = ([0-9]+)\s*',err)[1])
        assert a['input_sha']==endpoint['input_sha']
        assert a['output_sha']==endpoint['output_sha']
        if 'name' in a:
            assert sha(q/'artificial'/(n+'.in'))==a['input_sha']
            assert sha(q/'artificial'/(n+'.out'))==a['output_sha']
            receipts.append(dict(case=n,score=score0));continue
        b=q/'known'/n;dual=j(v/'retention-dual.json');replay=j(v/'integer_replay.json')
        assert sha(b/'input.txt')==a['input_sha']==cross[n]['input_sha256']
        assert sha(b/'tape.txt')==a['tape_sha']==cross[n]['original_tape_sha256']
        assert sha(v/'out.txt')==a['output_sha'] and a['static17']==int(cross[n]['absolute_official_score'])
        h=len(dual['capacities']);assert h==1000
        c=dual['capacities'];m=dual['mandatory'];y=dual['y_time'];p0=[0]
        assert len(y)==len(c)==len(m) and all(a+b==20 and a>=0 for a,b in zip(c,m,strict=True))
        for k in y:
            assert k>=0;p0.append(p0[-1]+k)
        dd=[0]*(h+1);kept=0
        for g,z0,k in zip(dual['gaps'],dual['z_gap'],dual['kept_bits'],strict=True):
            u,w=g['u']+1,g['v']
            assert 0<=u<w<h and z0>=0 and k in (0,1) and p0[w]-p0[u]+z0>=1
            dd[u]+=k;dd[w]-=k;kept+=k
        occ=0
        for t in range(h):occ+=dd[t];assert occ<=c[t]
        assert kept==sum(p*q0 for p,q0 in zip(c,y,strict=True))+sum(dual['z_gap'])
        assert len(dual['gaps'])-kept==dual['min_reloads']==a['minimum_reloads']
        assert replay['exact_score']['absolute']==score0
        assert replay['replay']['served']==1000 and replay['replay']['pours']==a['V'] and replay['replay']['ops']==a['ops']<=a['T']
        assert a['material']==a['D']*(a['V']-1000) and a['material']+1+a['color_rounded']==score0
        assert a['additional_D']==a['D']*a['minimum_reloads'] and a['difference_to_static17']==score0-a['static17']
        receipts.append(dict(case=n,score=score0,integer_dual_min=a['minimum_reloads'],static17=a['static17']))
    files=0
    if x.raw_root:
        for line in (d/'raw-members.sha256').read_text().splitlines():
            expected,f=line.split(maxsplit=1)
            assert sha(x.raw_root/f)==expected
            files+=1
    print(json.dumps(dict(official_integer_agreement=7,integer_duals=5,
          static17_total=sum(a['static17'] for a in z['known']),fixed_q19_total=sum(a['absolute'] for a in z['known']),
          same_inputs=True,raw_members_verified=files,receipts=receipts),indent=2))
if __name__=='__main__':main()
