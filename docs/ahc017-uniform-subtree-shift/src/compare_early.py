from pathlib import Path
import sys
p=Path(__file__).resolve().parent
mode=sys.argv[1]
assert mode in ('test','bench','tie')
base={'test':'test_mixed.cpp','bench':'bench_mixed.cpp','tie':'test_open_tie.cpp'}[mode]
s=(p/base).read_text().replace('#include "mixed.cpp"','#include "early.cpp"')
if mode=='test' or mode=='tie':s=s.replace('sparse17::ledger_shift(', 'sparse17::ledger_early(')
if mode=='bench':
    s=s.replace('const std::array base{0,1,3};std::array<int,3> order;', 'const std::array base{0,1,3,5};std::array<int,4> order;')
    s=s.replace('for(int i=0;i<3;i++)order[i]=base[(i+offset)%3];','for(int i=0;i<4;i++)order[i]=base[(i+offset)%4];')
    s=s.replace('for(int k=0;k<6;k++){','for(int k=0;k<8;k++){').replace('order[k<3?k:5-k]','order[k<4?k:7-k]')
Path(sys.argv[2]).write_text(s)
