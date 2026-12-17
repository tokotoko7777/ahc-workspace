#!/usr/bin/env python3
"""Validate every archived dialogue against the official inputs and independent board replay.
python3 -B verify_tapes.py RESULTS GENERATED_INPUTS RAW_REPLAY_DIR [--holdout]
Use results/holdout/runs, OUT/inputs and replays/holdout for the last step.
"""
import csv,gzip,hashlib,json,re,sys
from pathlib import Path
from replay import replay,sha
r,inp,logs=map(Path,sys.argv[1:4])
hold='--holdout' in sys.argv
tables={}
for f in sorted(inp.glob('*/meta.csv')):
    tables[sha(f)]=(f.parent,{z['file']:z for z in csv.DictReader(f.open())})
n=0
for table in sorted(r.glob('*/cases.csv')):
    tag=table.parent.name
    meta=json.loads(table.with_name('meta.json').read_text())
    folder,rows=tables[meta['inputs']]
    if hold:assert folder.name in ('natural','stress')
    else:assert folder.name in ('dev','pilot','test','front')
    for z in csv.DictReader(table.open()):
        name=z['file']
        tape=logs/tag/('-'.join([name,z['arm'],z['rep']])+'.log.gz')
        blob=gzip.decompress(tape.read_bytes())
        game=rows[name]
        assert all(z[k]==game[k] for k in ('seed','M','U'))
        data=(folder/'in'/(name+'.txt')).read_bytes()
        assert hashlib.sha256(data).hexdigest()==game['sha256']
        actions=[list(map(int,x.split())) for x in re.findall(rb'^Turn (.+)$',blob,re.M)]
        assert hashlib.sha256(repr(actions).encode()).hexdigest()==z['moves']
        expected=str(replay(data,actions))
        assert str(z['score'])==expected
        for fmt in (rb'^Score = (\d+)$',rb'^Raw score = (\d+)$'):
            assert re.findall(fmt,blob,re.M)==[expected.encode()]
        n+=1
print('verified replay count',n)
