#!/usr/bin/env python3
"""Make the scoreable C++ source; no nonstandard include paths or dependencies."""
from pathlib import Path
print('#pragma GCC optimize("O3")')
for name in ('packing.hpp','construct.hpp','driver.hpp'):
    s=(Path(__file__).parent/name).read_text().replace('#pragma once\n','')
    print(f'// {name}\n{s}')
