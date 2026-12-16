#!/usr/bin/env python3
"""Rebuild a portable executable/case-shard checkpoint without changing frozen bytes."""
import hashlib,json,re,sys,tarfile
from pathlib import Path
archive,place=map(Path,sys.argv[1:])
assert not place.exists()
sha=lambda x:hashlib.sha256(x).hexdigest()
with tarfile.open(archive,'r:gz') as z:
    names=set(z.getnames())
    static={"frozen.cpp","frozen.bin","frozen-sha.txt","gate.json","official-identity.json","checkpoint.json"}
    assert static.issubset(names)
    for name in names-static:
        assert re.fullmatch(r'(solutions-new/[0-9]{4}\.(out|json)|scored-new/[0-9]{4}\.json)',name)
    def data(n):return z.extractfile(n).read()
    desc=json.loads(data('checkpoint.json'))
    source,exe=data('frozen.cpp'),data('frozen.bin')
    assert (sha(source),sha(exe))==(desc['frozen_source_sha'],desc['frozen_exe_sha'])
    gate=json.loads(data('gate.json'))
    assert gate['passed'] and all(gate['rules'].values()) and gate['source_build_manifest_sha']==sha(data('frozen-sha.txt'))
    frozen=set(x.split('  ',1)[0] for x in data('frozen-sha.txt').decode().splitlines())
    assert frozen=={sha(source),sha(exe)}
    submitted=set(desc['complete'])|set(desc['solved_only'])
    assert len(submitted)==len(desc['complete'])+len(desc['solved_only'])
    for case in submitted:
        assert re.fullmatch(r'[0-9]{4}',case)
        q=json.loads(data('solutions-new/'+case+'.json'))
        assert q['case']==case and q['output_sha']==sha(data('solutions-new/'+case+'.out'))
        assert 0<q['wall_s']<6
        if case in desc['complete']:
            r=json.loads(data('scored-new/'+case+'.json'))
            assert r['output_sha']==q['output_sha'] and r['input_sha']==q['input_sha']
            assert r['score']>0 and r['independent'] and r['disconnected_days']==0
    actual=set(re.fullmatch(r'solutions-new/([0-9]{4})\.json',n).group(1) for n in names if re.fullmatch(r'solutions-new/[0-9]{4}\.json',n))
    assert actual==submitted
    for path in sorted(names):
        f=place/path;f.parent.mkdir(exist_ok=True,parents=True)
        f.write_bytes(data(path))
    (place/'frozen.bin').chmod(0o700)
    (place/'solutions-new'/'binary.txt').write_text(sha(exe)+'\n')
    info=dict(frozen_cpp_sha=sha(source),frozen_binary_sha=sha(exe),complete=len(desc['complete']),solved_only=len(desc['solved_only']),
        frozen_gate_sha=sha(data('gate.json')),provenance_source_label='immutable checkpoint')
    (place/'RESTORED.json').write_text(json.dumps(info,indent=2)+'\n')
    print(json.dumps(info,indent=2))
