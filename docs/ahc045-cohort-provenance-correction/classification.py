"""For frozen experiment cohort provenance only. Solvers must not import this."""
from pathlib import Path
import json
def provenance(r, spec):
    flags=r.get('flags')
    source_args=spec.get(r['split'])
    if flags is not None:
        return 'stress' if flags else 'natural'
    if not source_args:
        return 'unknown'
    if len(source_args)==1:
        return 'natural'
    assert len(source_args)==4
    assert [int(r[key])for key in ('M','L','W')]==source_args[1:]
    return 'stress'
def known(root,spec):
    result={}
    for q in ('dev','repeat2_inputs'):
        for z in json.loads((root/q/'original.json').read_bytes()):
            tag=provenance(z,spec)
            if z['sha256'] in result:
                assert result[z['sha256']]['class']==tag
            result[z['sha256']]={'class':tag,'root':q,'split':z['split'],'entry':z}
    return result
