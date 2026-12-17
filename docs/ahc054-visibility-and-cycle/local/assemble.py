#!/usr/bin/env python3
from pathlib import Path
import hashlib
here=Path(__file__).resolve().parent
old=(here/'incumbent.cpp').read_bytes()
assert hashlib.sha256(old).hexdigest()=='e2ab46683a9c0d4ab18ad90829d1cddafc05e6598a437a66cee1e545afb75426'
entry=b'int main(){return online54::act(Clock::now());}\n'
assert old.endswith(entry)
(here/'sight.cpp').write_bytes(old[:-len(entry)]+(here/'sight.inc').read_bytes())
