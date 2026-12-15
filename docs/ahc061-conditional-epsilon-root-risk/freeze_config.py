from pathlib import Path
p=Path(__file__).resolve().parent/'candidate.cpp'
s=p.read_text()
for flag in ('INTEGRATE_EPS','EXACT_ROOT'):
    needle=f'#ifndef {flag}\n#define {flag} 0\n'
    assert s.count(needle)==1
    s=s.replace(needle,needle.replace(' 0\n',' 1\n'))
p.write_text(s)
