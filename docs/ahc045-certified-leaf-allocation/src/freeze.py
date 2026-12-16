from pathlib import Path
import sys
p=Path(__file__).resolve().parent
key=sys.argv[1]
source,policy={
    'terminal':('terminal_before_big.cpp',{}),
    'terminal_more':('terminal_before_big.cpp',{'GROUP_MS':730,'SB_TERMINAL_INIT_TRIALS':60000,'SB_TERMINAL_INIT_STALE':6500}),
    'redirect':('terminal_before_big.cpp',{'SB_REDIRECT':14}),
    'redirect_more':('terminal_before_big.cpp',{'GROUP_MS':730,'SB_TERMINAL_INIT_TRIALS':60000,'SB_TERMINAL_INIT_STALE':6500,'SB_REDIRECT':14}),
    'big_shift':('terminal.cpp',{'SB_LATE_BIG':1,'SB_REDIRECT':14}),
    'big_spare':('terminal.cpp',{'SB_LATE_BIG':1}),
}[key]
s=(p/source).read_text()
import re
for label,value in policy.items():
    s,n=re.subn(r'^#define '+label+r' \d+$',f'#define {label} {value}',s,flags=re.M)
    assert n==1,(label,n)
dest=(p/(sys.argv[2] if len(sys.argv)>2 else 'frozen.cpp')).resolve()
assert p in dest.parents
dest.write_text(s)
