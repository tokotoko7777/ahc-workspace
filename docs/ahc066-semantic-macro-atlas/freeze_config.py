from pathlib import Path
p=Path(__file__).resolve().parent/'candidate.cpp'
s=p.read_text()
for flag in ('AHC066_LINK','AHC066_CARRY_GROUP','AHC066_SEMANTIC','AHC066_WINDOW'):
    needle=f'#ifndef {flag}\n#define {flag} 0\n'
    assert s.count(needle)==1
    s=s.replace(needle,needle.replace(' 0\n',' 1\n'))
p.write_text(s)
