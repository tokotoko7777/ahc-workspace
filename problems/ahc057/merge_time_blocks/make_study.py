#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
old=(p/"prior.cpp").read_text().split("int main() {",1)[0]
ext=(p/"extension.inc").read_text()
for flag,arm in (('--control',0),('--fixed',1),('--perturb',3)):
    if flag in sys.argv[1:]:ext=ext.replace('#define AHC057_ARM 4 ',f'#define AHC057_ARM {arm} ',1)
print(old.replace('#include <algorithm>','#include <algorithm>\n#include <bit>\n#include <cassert>\n#include <random>')+
     '\n'+ext+'\nint main(){return run057(Clock057::now());}')
