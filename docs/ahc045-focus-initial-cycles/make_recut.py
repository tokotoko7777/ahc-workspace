from pathlib import Path
from hashlib import sha256
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path)
p.add_argument('inc',type=Path)
p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=[1,2],default=1)
a=p.parse_args()
assert sha256(a.base.read_bytes()).hexdigest()=='6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db'
s=a.base.read_text()
def patch(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
patch('\nint main() {','\n#define EARLY_RECUT_MODE '+str(a.mode)+'\n'+a.inc.read_text()+'\nint main() {')
patch('static void small(Model& m,G& G0,std::vector<Edges>& known,Flow& f){',
      'static void small(Model& m,G& G0,std::vector<Edges>& known,Flow& f,int reuse_ms){')
patch('t0+std::chrono::milliseconds(36));','t0+std::chrono::milliseconds(36-reuse_ms));')
patch('    const int strict_q=model.budget;',
      '    const int reuse_ms=early_recut045::run(model,group,known);\n    const int strict_q=model.budget;')
patch('qflow045::small(model,group,known,f);','qflow045::small(model,group,known,f,reuse_ms);')
a.out.write_text(s)

