from pathlib import Path
p=Path(__file__).parent
s=(p/'global_phase.cpp').read_text()
a='#include <utility>\nnamespace boundary {'
assert a in s
s=s.replace(a,'''#include <utility>
#ifndef REGION_PRAGMA
#define REGION_PRAGMA 1
#endif
#if REGION_PRAGMA
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace boundary {''',1)
a='}\n\n#ifndef FAST_PICKER'
assert a in s
s=s.replace(a,'}\n#if REGION_PRAGMA\n#pragma GCC pop_options\n#endif\n\n#ifndef FAST_PICKER',1)
(p/'hot_phase.cpp').write_text(s)
s=(p/'fixed_boundary.cpp').read_text().replace('#include "research.cpp"','#include "hot_phase.cpp"')
(p/'fixed_hot.cpp').write_text(s)
