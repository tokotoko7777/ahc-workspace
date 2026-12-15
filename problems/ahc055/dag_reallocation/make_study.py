#!/usr/bin/env python3
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
old=(here/'prior.cpp').read_text()
header=old.split('int main() {',1)[0]
new=(here/('early_direct_repair.inc' if '--early' in sys.argv[1:] else 'extension.inc')).read_text()
if '--safe' in sys.argv[1:]:
    assert '#define AHC055_ARM 3 ' in new
    new=new.replace('#define AHC055_ARM 3 ', '#define AHC055_ARM 1 ',1)
assert '#pragma GCC optimize("O3")' in header and 'struct Model' in header
print(header.replace('#include <algorithm>','#include <algorithm>\n#include <array>\n#include <bit>\n#include <cassert>')+'\n'+new+'\nint main(){return solve055(Clock::now());}')
