from pathlib import Path
import sys
src=Path(__file__).resolve().parent
a=(src/'k6_probe.cpp').read_text()
for f in ('k6_exact.hpp','k6_geometry.hpp'):
    mark=f'#include "{f}"'
    assert a.count(mark)==1
    a=a.replace(mark,(src/f).read_text().removeprefix('#pragma once\n'))
Path(sys.argv[1]).write_text(a)
