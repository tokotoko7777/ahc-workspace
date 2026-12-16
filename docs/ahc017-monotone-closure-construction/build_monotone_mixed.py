#!/usr/bin/env python3
"""Review score transfers by comparing warm construction and search improvements separately."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-compose.cpp').read_text()
partial=(p/'engine-monotone-batch.cpp').read_text()
a='#ifndef AHC017_MONOTONE\n'
b='#ifndef AHC017_NO_MAIN\nint main()'
lo=partial.index(a);hi=partial.index(b,lo)
assert s.count(b)==1
s=s.replace(b,partial[lo:hi]+b)
a='    auto [start,connected]=archived_warm(r,conflict);\n'
b='    std::vector<int> res=start;'
lo=partial.index(a);hi=partial.index(b,lo)
assert s.count(a)==1
s=s.replace(a,partial[lo:hi])
a='#if AHC017_MODE != 0\n    if(connected){'
assert s.count(a)==1
s=s.replace(a,'#if AHC017_MODE != 0 && AHC017_BUILD_ONLY == 0\n    if(connected){')
a='    const auto& mb=monobatch17::stats;'
b='    std::uint64_t hash=1469598103934665603ULL;'
lo=partial.index(a);hi=partial.index(b,lo)
assert s.count(b)==1
s=s.replace(b,partial[lo:hi]+b)
(p/'engine-monotone-mixed.cpp').write_text(s)
