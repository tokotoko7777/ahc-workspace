from pathlib import Path
p=Path(__file__).parent
s=(p/'candidate.cpp').read_text()
a='struct ReuseProbe056 {'
assert s.count(a)==1
s=s.replace(a,(p/'direct.part').read_text()+'\n'+a,1)
s=s.replace('const FlatCompile& map;','const WildIndex056& map;')
a='struct WildCompile {\n    FlatCompile map;'
assert s.count(a)==1
s=s.replace(a,'struct WildCompile {\n    WildIndex056 map;')
a='map.stamp[i]=map.epoch;map.key[i]=k;map.symbol[i]=id;'
assert s.count(a)==1
s=s.replace(a,'map.record(i,k,id);')
if (p/'direct.cpp').exists():
    pass
(p/'direct.cpp').write_text(s)
s=(p/'fixed.cpp').read_text()
a='#ifdef KERNEL_BRIDGE\n#include "bridge.cpp"'
assert a in s
s=s.replace(a,'#ifdef KERNEL_DIRECT\n#include "direct.cpp"\n#elif defined(KERNEL_BRIDGE)\n#include "bridge.cpp"',1)
s=s.replace('#ifdef KERNEL_PROBE','#if defined(KERNEL_PROBE) || defined(KERNEL_DIRECT)')
(p/'fixed_direct.cpp').write_text(s)
