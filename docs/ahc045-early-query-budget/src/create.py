from pathlib import Path
from hashlib import sha256
import argparse
p=argparse.ArgumentParser();p.add_argument('name');p.add_argument('kv',nargs='*');args=p.parse_args()
here=Path(__file__).resolve().parent
base=(here/'incumbent.cpp').read_text()
assert sha256(base.encode()).hexdigest()=='6461b643845a5dcbc63979a63e75f3530931d1ac4c3f7b16539969ccdcc7601d'
if args.name!='old_audit':
    a=base.index('static EarlyObservation045 initial_observe(')
    b=base.index('struct PriorRegroup {',a)
    base=base[:a]+(here/'wave.inc').read_text()+'\n'+base[b:]
    base=base.replace('m.budget-exact-22','m.budget-m.used-exact-22')
    base=base.replace('#pragma GCC optimize("O3")\n','')
    head='#pragma GCC optimize("O3")\n'
    for item in args.kv:
        name,v=item.split('=')
        head+=f'#ifndef {name}\n#define {name} {v}\n#endif\n'
    if any(k.startswith('IQ_FASTER=1') for k in args.kv):
        import optim
        base=optim.make_fast(base)
    if 'IQ_V3=1' in args.kv:
        import v3
        base=v3.alter(base)
    if any(k.startswith('IQ_PAIR=') for k in args.kv):
        import pair
        base=pair.inject(base)
    base=head+base
base=base.replace('    EarlyObservation045 early;','''    EarlyObservation045 early;
#ifdef IQ_AUDIT
    std::vector<int> init_flat;init_flat.reserve(model.n);
#endif''')
base=base.replace('    std::vector<Edges> known(model.m);','''#ifdef IQ_AUDIT
    for(auto& a:group)for(int x:a)init_flat.push_back(x);
#endif
    std::vector<Edges> known(model.m);''')
base=base.replace('    std::cout<<std::flush;\n#ifdef AHC045_DIAGNOSTIC','''    std::cout<<std::flush;
#ifdef IQ_AUDIT
    std::string stamp="IQINIT";
    for(int x:init_flat)stamp+=" "+std::to_string(x);
    std::cerr<<stamp<<'\\n';
#endif
#ifdef AHC045_DIAGNOSTIC''')
assert base.count('IQINIT')==1
f=here/(args.name+'.cpp')
if f.exists():assert f.read_text()==base, "refusing silent version change"
f.write_text(base)
print(sha256(f.read_bytes()).hexdigest(),f.name)
