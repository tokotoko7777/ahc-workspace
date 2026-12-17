from pathlib import Path
from hashlib import sha256
import argparse
p=argparse.ArgumentParser()
p.add_argument('--source',type=Path,default=Path('run/live-strong.cpp'))
p.add_argument('--mode',type=int,choices=(1,2),default=2)
p.add_argument('--out',type=Path,default=Path('run/skip.cpp'))
a=p.parse_args()
r=a.source.read_bytes();assert sha256(r).hexdigest()=='af116d45042d308d66175f34932712106e9709231484ccb69dc81e3e7080efc3'
s=f'#define SKIP_PROOF_MODE {a.mode}\n'+r.decode()
def swap(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
swap('namespace component30 {void report();}', 'namespace component30 {void report();}\nnamespace skip_proof30 {void print();}')
swap('component30::report();signatures30::print();','component30::report();signatures30::print();skip_proof30::print();')
needle='namespace terminal {\nvoid improved(Solver& s,int mode,Clock::time_point stop){'
base=Path(__file__).parent
swap(needle,'\n'.join((base/q).read_text() for q in ('factor.inc','predict.inc','skip_hook.inc'))+'\n'+needle)
swap('Clock::now()<end?book.get(s,p,end):std::shared_ptr<const signatures30::Exact>{};',
     'Clock::now()<end?skip_proof30::look(s,p,book,end):std::shared_ptr<const signatures30::Exact>{};')
a.out.write_text(s)
