from pathlib import Path
import sys
s=Path(__file__).with_name('v4.cpp').read_text()
s=s.replace('    int ledger(','''    std::array<Mask,3> pool{};
    int ledger(''')
s=s.replace('        int best=0,num=limit;', '''        auto remember=[&](int stage,int count){
            pool[stage]=0;
            for(int j=0;j<count;j++)pool[stage]|=bit(ranks[active[j]].second);
        };
        int best=0,num=limit;
        remember(0,num);''')
s=s.replace('            if(sample+1==work*3/4&&num>2){','''            if(sample+1==work/2)remember(1,num);
            if(sample+1==work*3/4&&num>2){''')
s=s.replace('        finalists+=num;', '        remember(2,num);\n        finalists+=num;')
Path(sys.argv[1]).write_text(s)
