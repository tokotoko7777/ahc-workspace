#!/usr/bin/env python3
from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=(h/'prior.cpp').read_text()
def replace(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
s=s.replace('#include <algorithm>','#include <algorithm>\n#include <cassert>',1)
replace('        return true;\n    }','        prepare_groups();\n        return true;\n    }')
replace('    int choose(int turn,',(h/'search.inc').read_text()+'\n    int choose(int turn,')
replace('#ifdef AHC061_ROLLOUT_TWO\n        pick=', '''        if(mode>0)return ledger(ranked,probs,turn,deadline);
#ifdef AHC061_ROLLOUT_TWO
        pick=''')
replace('int main() {','''#ifndef AHC061_DIFFERENTIAL
int main(int argc,char** argv) {''')
replace('    const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(1600);\n    Problem p;', '''    Problem p;
    p.mode=6;
#ifdef STUDY
    if(argc>1)p.mode=std::atoi(argv[1]);
    if(argc>2)p.paths=std::atoi(argv[2]);
    if(argc>3)p.depth_cap=std::atoi(argv[3]);
    if(argc>4)p.shortlist=std::atoi(argv[4]);
    if(argc>5)p.budget_ms=std::atoi(argv[5]);
    if(argc>6)p.algorithm_seed=std::strtoul(argv[6],nullptr,10);
#endif
    const auto start=std::chrono::steady_clock::now();
    const auto end=start+std::chrono::milliseconds(p.mode?p.budget_ms:1600);''')
replace('        int a=p.choose(t,deadline);','''        const auto now=std::chrono::steady_clock::now();
        const auto deadline=std::min(end,now+std::max(std::chrono::steady_clock::duration::zero(),(end-now)/(p.T-t)*2));
        int a=p.choose(t,p.mode?deadline:end);''')
replace('    std::cerr<<"Raw score = "', '''#ifdef STUDY
    std::cerr<<"Telemetry "<<p.visited<<' '<<p.horizon_sum<<' '<<p.finalists<<' '<<p.shortfall<<' '<<p.own_changes<<'\\n';
#endif
    std::cerr<<"Raw score = "''')
s+='\n#endif\n'
Path(sys.argv[1]).write_text(s)
