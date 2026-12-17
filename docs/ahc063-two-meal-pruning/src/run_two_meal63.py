#!/usr/bin/env python3
"""Two meal frozen-root study; uses only previously used development data."""
import argparse, csv, hashlib, json, re, subprocess
from pathlib import Path
from judge import replay

SOURCE_HASH = 'f08690b3732fc3b9d086798288648abb0a9f720d38b902c12bf531b41014c0ab'
EXPECTED = [('time_natural',f'{i:04}') for i in range(3)]+[('time_dense',f'{i:04}') for i in range(3)]
def sha(b): return hashlib.sha256(b).hexdigest()
def baseline(root, all_cases=False):
    table = root/'run/timed20/score.tsv'
    rows = [r for r in csv.DictReader(table.open(),delimiter='\t') if r['arm']=='old']
    cases = []
    for r in rows:
        g,i = r['cohort'],r['case']
        inp = root/'run'/g/'in'/f'{i}.txt'
        old = root/'run/timed20'/f'{g}.{i}.old.out'
        meta = {x['file']:x for x in csv.DictReader((root/'run'/g/'meta.csv').open())}[i]
        assert sha(inp.read_bytes())==meta['input_sha256'] and sha(old.read_bytes())==r['sha256']
        assert int(meta['seed'])==int(r['seed'])
        check = replay(inp.read_bytes(),old.read_bytes())
        assert all(check[k]==int(r[k]) for k in ('cost','turn','error','missing'))
        cases.append((r,inp,old))
    if not all_cases:
        take = [a for g in ('time_natural','time_dense')
                for a in sorted((r for r in cases if r[0]['cohort']==g and (int(r[0]['error']) or int(r[0]['missing']))),key=lambda a:a[0]['case'])[:3]]
        assert [(v['cohort'],v['case']) for v,_,_ in take]==EXPECTED
        return take
    return cases

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--bin', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--vis', type=Path)
    a=parser.parse_args()
    root,binary,out=map(Path.resolve,(a.root,a.bin,a.out))
    assert sha((root/'run/incumbent.cpp').read_bytes())==SOURCE_HASH
    vis=a.vis.resolve() if a.vis else root/'official/unpacked/tools/target/release/vis'
    cases=baseline(root)
    out.mkdir(parents=True)
    summary=[]
    for r,I,O in cases:
        stem=f"{r['cohort']}.{r['case']}"
        D=I.read_bytes()
        old=O.read_bytes()
        A=out/f'{stem}.early.out'
        B=out/f'{stem}.late.out'
        Q=subprocess.run([binary,O,A,B],input=D,capture_output=True,timeout=30,check=True)
        meta=json.loads(Q.stdout)
        (out/f'{stem}.tree.json').write_bytes(Q.stdout)
        score={}
        official_logs=[]
        for name,path in [('old',O),('early',A),('late',B)]:
            official=subprocess.run([vis,I,path],cwd=out,capture_output=True,timeout=5,check=True)
            match=re.fullmatch(rb'\s*Score = (\d+)\s*',official.stdout)
            assert match is not None, (stem,name,official.stdout,official.stderr)
            point=int(match[1])
            b=path.read_bytes()
            s=replay(D,b)
            assert s['cost']==point==meta[name]
            assert s['cost']==s['turn']+10000*s['error']+20000*s['missing']
            assert s['cost']<=int(r['cost'])
            score[name]={**s,'sha256':sha(b),'official':point}
            official_logs.append(dict(arm=name,stdout=official.stdout.decode(),stderr=official.stderr.decode()))
        for w in meta['windows']:
            for arm in w['arms']:
                assert len(arm['continuations'])==w['K']
            assert w['selected_union']<=2*w['K']
        row=dict(case=stem,seed=int(r['seed']),input_sha256=sha(D),source_hash=SOURCE_HASH,
                 bin_sha256=sha(binary.read_bytes()), score=score, tree=meta, official_logs=official_logs)
        summary.append(row)
        print(json.dumps(row,separators=(',',':')),flush=True)
    (out/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
    table=out/'score.csv'
    with table.open('w') as f:
        cols=['case','seed','input_sha256','arm','cost','turn','error','missing','cuts','eaten','length','sha256','official']
        wr=csv.DictWriter(f,fieldnames=cols)
        wr.writeheader()
        for x in summary:
            for name,s in x['score'].items():
                wr.writerow(dict(case=x['case'],seed=x['seed'],input_sha256=x['input_sha256'],arm=name,**s))
if __name__=='__main__': main()
