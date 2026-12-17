from pathlib import Path
import sys
b=Path(sys.argv[1]).read_text()
inc=Path(sys.argv[2]).read_text()
tag='static Board palette('
assert b.count(tag)==1
b=b.replace(tag,inc+'\n'+tag,1)
for name,k in [('f',24),('result',36)]:
    t=f'    auto {name}=solve(h,old,rules,{k},stop);'
    assert b.count(t)==1
    b=b.replace(t, f'#if AHC022_DIP_FISTA\n    auto {name}=solveFast(h,old,rules,{k},stop);\n#else\n'+t+'\n#endif')
print(b,end='')
