#!/usr/bin/env python3
from pathlib import Path
from hashlib import sha256
import argparse
p=argparse.ArgumentParser()
for x in ['base','header','stage','out']:p.add_argument(x,type=Path)
p.add_argument('--mode',type=int,choices=[1,2],default=1)
p.add_argument('--capture',action='store_true')
a=p.parse_args()
assert sha256(a.base.read_bytes()).hexdigest()=='6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db'
s=a.base.read_text()
def patch(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
patch('\nint main() {', '\n#define AXIS_FIT045 '+str(a.mode)+'\n'+a.header.read_text()+'\n'+a.stage.read_text()+'\nint main() {')
patch('    if constexpr(LATENT_ENABLE)latent(model,nullptr,certified_mst::Clock::time_point::max(),\n'
      '              (QF_TAIL||QF_CORE||QF_REPART) && model.used<strict_q?&final_particles:nullptr);',
      r'''    if constexpr(LATENT_ENABLE){
        auto* out=(QF_TAIL||QF_CORE||QF_REPART) && model.used<strict_q?&final_particles:nullptr;
        if(model.limit<=6 && 5*big>=3*(model.n-model.m))latent_axis_fit045::run(model,out);
        else latent(model,nullptr,certified_mst::Clock::time_point::max(),out);
    }''')
a.out.write_text(s)

