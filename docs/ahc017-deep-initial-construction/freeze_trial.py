#!/usr/bin/env python3
"""Embed the chosen development-only constant flags before hearing any heldout result."""
import hashlib,json,subprocess,sys
from pathlib import Path
engine,directory,tag=map(str,sys.argv[1:4])
src=Path(engine).resolve(); folder=Path(directory).resolve(); folder.mkdir(parents=True,exist_ok=True)
a=sys.argv[4:]
assert all(k.replace('_','').isalnum() and v.isdecimal() for k,v in [q.split('=',1) for q in a])
assert not any('DIAG' in x or 'FIXED_PROPOSALS' in x for x in a)
out=folder/'candidate.cpp'
assert not out.exists(),f'already frozen {out}'
flags='\n'.join('#define '+q.replace('=',' ',1) for q in a)
out.write_text('// Frozen on generated development cases, before opening holdout: '+tag+'\n'+flags+'\n'+src.read_text())
exe=folder/'candidate'
subprocess.run(['g++','-std=gnu++23',str(out),'-o',str(exe)],check=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
(folder/'FREEZE.json').write_text(json.dumps(dict(label=tag,engine=src.name,engine_sha=sha(src),source_sha=sha(out),binary_sha=sha(exe),flags=a),indent=2)+'\n')
(folder/'FROZEN_SOURCE_AND_BUILD.txt').write_text(''.join(f'{sha(p)}  {p}\n' for p in (out,exe)))
print((folder/'FREEZE.json').read_text())
