from pathlib import Path
import hashlib
assert hashlib.sha256(Path('incumbent.cpp').read_bytes()).hexdigest()=='a040365864109aec4d063f9a13a16b5f5360aca14644517872844eb38d7db958'
seen=set(Path('../d2-gate/exclusions.txt').read_bytes().split())
for x in Path('../d2-gate/dev').glob('*/all_seeds.txt'):seen.update(x.read_bytes().split())
s=b''.join(k+b'\n'for k in sorted(seen,key=int))
p=Path('exclusions.txt');p.write_bytes(s)
Path('cohort.py').write_text(Path('../d2-gate/cohort.py').read_text().replace('polar-gate','ford-replay'))
print(len(seen),hashlib.sha256(s).hexdigest())
