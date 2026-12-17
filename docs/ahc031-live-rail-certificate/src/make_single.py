#!/usr/bin/env python3
from pathlib import Path
import hashlib,sys
parent=Path(sys.argv[1]).resolve()
archive=parent/"checkpoints"/"publish-git"
src=(archive/"ahc031-joint-rail-wedge/src/incumbent.cpp").read_bytes()
assert hashlib.sha256(src).hexdigest()=="5a76c17bf57b6f97b2e1baa62e54e1652f58d79f02b0d170059dc371e92e39a2"
out=src.decode()
patch=(Path(__file__).resolve().parent/"live-repair.cpp.inc").read_text()
for h in (archive/"ahc031-joint-rail-wedge/library/rail-subset-shortage.hpp",
          archive/"ahc031-fixed-rail-certificate/src/fixed-rail-envelope.hpp"):
    patch=h.read_text().replace("#pragma once\n","",1)+"\n"+patch
marker="#ifndef AHC031_TEST\nint main(){"
assert out.count(marker)==1
out=out.replace(marker,patch+"\n#ifndef AHC031_TEST\nint main(int argc,char** argv){")
marker="    const auto outerEnd=start+chrono::milliseconds(AHC031_TOTAL_MS);"
assert out.count(marker)==1
out=out.replace(marker,'''    const int arm=argc==2?atoi(argv[1]):2;
    assert(0<=arm&&arm<=3);
    const auto outerEnd=start+chrono::milliseconds(AHC031_TOTAL_MS+(arm==1?45:0));''')
marker="    const int railTime=rails31::reserve(s);"
assert out.count(marker)==1
out=out.replace(marker,marker+'''
    const int spare=rails31::spare(s);
    const bool eligible=spare>31*s.n&&spare<=20000;
    const bool replaceLate=eligible&&arm>=2;
    const auto oldTailEnd=outerEnd-chrono::milliseconds(replaceLate?45:0);
    auto capOld=[&](auto t){return min(t,oldTailEnd);};''')
a=out.index("    if(railTime>0&&actual>1){")
b=out.index("    Score rgain=0;",a)
pre,block,suf=out[:a],out[a:b],out[b:]
import re
block=re.sub(r'(?<=[,])outerEnd(?=,|\))','oldTailEnd',block)
block=re.sub(r'(?<=[,])(outerEnd-chrono::milliseconds\([^\n]*?\))(?=,|\))',r'capOld(\1)',block)
assert block.count('capOld(')==4 and block.count('oldTailEnd')==5,block
hook='''
    const bool diag=argc==2;
    if(replaceLate)live_rail_cert::search(s,output,actual,outerEnd,arm==2,diag);
    if(diag){
        const auto q=live_rail_cert::book;
        cerr<<"CERT "<<arm<<' '<<spare<<' '<<railTime<<' '<<int(eligible)<<' '<<int(replaceLate)
            <<' '<<q.before<<' '<<q.fingerprint<<' '<<q.masks<<' '<<q.cert<<' '<<q.pairs
            <<' '<<q.full_jobs<<' '<<q.changed<<' '<<q.gain<<' '<<q.us<<char(10);
    }
'''
Path(sys.argv[2]).write_text(pre+block+hook+suf)
