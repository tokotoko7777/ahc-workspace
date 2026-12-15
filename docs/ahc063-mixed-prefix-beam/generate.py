#!/usr/bin/env python3
from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=(h/'prior.cpp').read_text()
def replace(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
replace('#include <vector>','#include <vector>\n#include <cassert>\n#include <cmath>\n#include <unordered_set>\n#include <cstdlib>')
replace('    std::pair<int,std::string> solve() const {','''    std::pair<int,std::string> solve_old(int rounds,Clock::time_point deadline,int start=0) const {''')
replace('        const auto deadline=Clock::now()+std::chrono::milliseconds(1600);\n','')
replace('for(int run=0;run<12 &&','for(int run=start;run<start+rounds &&')
replace('};\nint main() {',(h/'search.inc').read_text()+'''
    std::pair<int,std::string> solve(int mode,int ms,int width,int repair_depth,uint32_t seed) const {
        const auto deadline=Clock::now()+std::chrono::milliseconds(ms);
        if(mode<2)return solve_old(mode==0?12:1000000,deadline);
        auto [value,ops]=solve_old(12,deadline);
        CompactSearch engine(*this,value,std::move(ops));
        RNG random{seed};
        if(mode>=6){
          const auto warm_done=min(deadline,Clock::now()+std::chrono::milliseconds(ms/3));
          int runs=12;
          int driver=mode==6?12:18;
          while(Clock::now()<warm_done){
            auto [s,path]=solve_old(driver,warm_done,runs);
            if(s<engine.incumbent)engine.incumbent=s,engine.best=std::move(path);
            runs+=driver;
          }
          auto roots=engine.pivots(engine.best,mode>=7);
          for(int i=int(roots.size())-1;i>=0&&Clock::now()<deadline;--i)
            engine.beam(width,mode>=8?8:5,repair_depth,deadline,random,&roots[i]);
        }
        engine.beam(width,mode,mode>=4?repair_depth:0,deadline,random);
        if(mode>=3)
          for(int a=0;a<12&&Clock::now()<deadline;++a){
            engine.beam(a%3==1?width/2+1:width,mode,mode>=4?repair_depth:0,deadline,random);
          }
        for(int i=0;i<150&&Clock::now()<deadline;++i){
          engine.ledger.clear();
          engine.fast_tail(engine.root(),-1,random,0,deadline);
        }
#ifdef STUDY
        std::cerr<<"counters "<<value<<' '<<engine.states<<' '<<engine.children<<' '
                 <<engine.repairs<<' '<<engine.escaped<<' '<<engine.passes<<' '<<engine.recoveries<<' '<<engine.recovered<<'\\n';
#endif
        return {engine.incumbent,std::move(engine.best)};
    }
};
#ifndef AHC063_TEST
int main(int argc,char** argv) {''')
replace('    const auto [value,ops]=p.solve();','''    int mode=7,ms=850,width=48,repair=9;
    uint32_t seed=83915227;
#ifdef STUDY
    if(argc>1)mode=atoi(argv[1]);
    if(argc>2)ms=atoi(argv[2]);
    if(argc>3)width=atoi(argv[3]);
    if(argc>4)repair=atoi(argv[4]);
    if(argc>5)seed=strtoul(argv[5],nullptr,10);
#endif
    const auto [value,ops]=p.solve(mode,ms,width,repair,seed);''')
s+='\n#endif\n'
Path(sys.argv[1]).write_text(s)
