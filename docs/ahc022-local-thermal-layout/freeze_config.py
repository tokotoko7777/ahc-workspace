from pathlib import Path
p=Path(__file__).resolve().parent/'candidate.cpp'
s=p.read_text()
for flag,a,b in [('AHC022_LAYOUT','0','1'),('AHC022_AMPLITUDE_RESERVE','4700','6200'),('AHC022_ROW_SIMD','0','1')]:
 x=f'#ifndef {flag}\n#define {flag} {a}\n'
 assert s.count(x)==1
 s=s.replace(x,x.replace(f' {a}\n',f' {b}\n'))
p.write_text(s)
