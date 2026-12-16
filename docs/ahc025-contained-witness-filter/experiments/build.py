#!/usr/bin/env python3
from pathlib import Path
d=Path(__file__).resolve().parent
s=(d/'incumbent.cpp').read_text()
line='#ifndef AHC025_CERT_TEST\nint main() {'
assert s.count(line)==1
s=s.replace(line,(d/'ruler.inc').read_text()+'\n'+line)
old='''        forest025::posteriorStart(b,*calibrated,rng,stop,75000);
        for(int i=0;i<n;++i)b.w[i]=std::max(.0001,calibrated->mean[i]);'''
assert s.count(old)==1
s=s.replace(old,'''        const bool active=(d>=3&&d<=7&&q>=3*n);
        forest025::posteriorStart(b,*calibrated,rng,stop,75000+(active?WB_EXTRA:0));
        for(int i=0;i<n;++i)b.w[i]=std::max(.0001,calibrated->mean[i]);
        if constexpr(WB_MODE){
            if(active){
                scale.model=calibrated.get();
                ruler25::run(b,scale,book,*calibrated,rng,stop,WB_MODE);
                scale.model=nullptr;
            }
        }''')
(d/'engine.cpp').write_text(s)
