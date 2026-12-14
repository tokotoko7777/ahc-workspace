#!/usr/bin/env python3
from pathlib import Path
import sys
base,degree,patch=[Path(f).read_text() for f in sys.argv[1:4]]
sys.stdout.write(base.replace(
    '#include "../../library/degree-two-components.hpp"',degree.replace('#pragma once',''),1).replace(
    '#include "contracted-patch.hpp"',patch.replace('#pragma once',''),1))

