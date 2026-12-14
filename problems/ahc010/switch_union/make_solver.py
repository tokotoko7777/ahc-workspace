#!/usr/bin/env python3
"""Emit standalone GNU C++23 from three pinned public dependencies and experiment modules."""
import hashlib
import pathlib
import sys
src,degree,patch,here=(pathlib.Path(x) for x in sys.argv[1:5])
base=src.read_text()
assert 'struct Board {' in base and '#ifdef AHC010_PATCH_DIAGNOSTIC' in base
i=base.index('#if defined(AHC010_PATCH_DIAGNOSTIC) || defined(AHC010_PATCH_TEST)')
body=base[:i].replace('#include "../../library/degree-two-components.hpp"',degree.read_text().replace('#pragma once',''),1)
sys.stdout.write('#pragma GCC optimize("O3")\n'+body)
sys.stdout.write(patch.read_text().replace('#pragma once','')+'\n')
sys.stdout.write((here/'fusion.inc').read_text()+'\n} // namespace\n')
sys.stdout.write((here/'solver.inc').read_text())
