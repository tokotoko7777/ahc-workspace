"""Future diagnostic-source builder only. Do not use until the stage is authorized."""
from pathlib import Path
from hashlib import sha256
import re,sys
original,new,header,out=map(Path,sys.argv[1:])
h=header.read_bytes()
assert sha256(h).hexdigest()=='89c5aece2d51a853f02e89f7e0c4481d714b1d3a5fc8105ebaf90055eee618d1'
src=[
 ('A',original,4,'3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589'),
 ('D-and-B',new,5,'c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919'),
]
out.mkdir(parents=True,exist_ok=False)
for arm,p,n,digest in src:
    b=p.read_bytes()
    assert sha256(b).hexdigest()==digest
    s,k=re.subn(r'(?:std::)?chrono::steady_clock','::ReplayClock48',b.decode())
    assert k==n
    z=out/f'clock-{arm}.cpp'
    z.write_text(h.decode()+'\n'+s)
    print(arm,k,sha256(z.read_bytes()).hexdigest())
