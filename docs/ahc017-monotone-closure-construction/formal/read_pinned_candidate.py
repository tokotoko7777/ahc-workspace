#!/usr/bin/env python3
"""Read only the owner's earlier frozen score rows after new development is locked."""
import csv,io,json,sys,tarfile
from pathlib import Path
prior,out=map(Path,sys.argv[1:])
out.mkdir(parents=True,exist_ok=True)
known='e6398933d84a0fab84310dde535f4083c1ff44ebd939a5620cebe15afbfaf410'
all_=[]
with tarfile.open(prior,'r:gz') as f:
    doc=json.load(f.extractfile('publication/official_result/summary.json'))
    assert doc['ordered_inputs_sha256']==known
    assert doc['arms']['frozen']['fixed']==1765773274132
    assert doc['arms']['frozen']['absolute_total']==20023869403
    for k in range(0,2000,100):
        name=f'publication/official_result/cases-{k:04}.csv'
        for r in csv.DictReader(io.TextIOWrapper(f.extractfile(name))):
            p='frozen_'
            q=dict(case=r['file'],input_sha=r['input_sha256'],output_sha=r[p+'output_sha'],score=int(r[p+'score']),
                   wall_s=float(r[p+'wall_s']),official_s=float(r[p+'official_s']),
                   disconnected_days=int(r[p+'disconnected_days']),independent=r[p+'independent'].lower()=='true')
            assert q['score']>0 and q['disconnected_days']==0
            assert q['case']==f'{len(all_):04d}'
            all_.append(q)
assert len(all_)==2000 and sum(x['score'] for x in all_)==20023869403
for q in all_:(out/(q['case']+'.json')).write_text(json.dumps(q)+'\n')
