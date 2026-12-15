#!/usr/bin/env python3
from pathlib import Path
here=Path(__file__).resolve().parent
old=(here/'prior.cpp').read_text()
header=old.split('int main(){',1)[0]
new=(here/'extension.inc').read_text()
assert '#pragma GCC optimize("O3")' in header and 'struct Problem' in header
print(header+'namespace {\n'+new+'}\nint main(){return act(Clock::now());}')
