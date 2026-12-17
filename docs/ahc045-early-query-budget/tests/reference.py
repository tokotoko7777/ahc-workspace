from pathlib import Path
from hashlib import sha256
x=Path('src/nominee.cpp').read_text()
a=x.index('template<int MaxK, class Cost>');b=x.index('struct Window {',a)
code=x[a:b]
head='''#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-early-query-budget
// MIT. Fixed-prefix experiment used in src/nominee.cpp (namespace iq045).
#include <algorithm>
#include <cassert>
#include <bit>
#include <cstdint>
#include <limits>

namespace ahc_stable_prefix {
// Preconditions: 0<k<=min(n,MaxK), n<=65535. distance(i) is an IEEE-754
// nonnegative finite float for all i. a=-1 means no forced first element;
// otherwise 0<=a<n. Caller owns k outputs. Ties use ascending index.
'''
header=Path('library/stable_topk_float.hpp')
if header.exists():assert header.read_text()==head+code+'}\n'
else: header.write_text(head+code+'}\n')
print('Exact named-body extraction',sha256(code.encode()).hexdigest())
