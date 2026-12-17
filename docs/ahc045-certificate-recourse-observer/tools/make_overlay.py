#!/usr/bin/env python3
"""Create a NEW overlay from the exact pinned original; no build/run and no import side effect."""
import argparse
from hashlib import sha256
from pathlib import Path

PIN = "6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db"
TOP = b'#pragma GCC optimize("O3")\n'
SEAM = b'    // The mandatory work cannot be traded for exploratory probes.\n'
TAIL = b'''             <<sum.dead<<' '<<sum.checked<<'\\n';
#endif
}

#endif
'''
CLOCK = b'using Clock = std::chrono::steady_clock;\n'
ADAPTER_HEADER = b'#ifdef AHC045_OBSERVE_ONLY\n#include "recourse_observer.hpp"\n#endif\n'
ADAPTER_SEAM = b'''#ifdef AHC045_OBSERVE_ONLY
    ahc045_probe::capture(m,sets,known,missing);
#endif
'''
ADAPTER_END = b'''#ifdef AHC045_OBSERVE_ONLY
    ahc045_probe::analyze_after_output(model,std::cerr);
#endif
'''
TEST_HEADER = b'#include "recourse_test_clock.hpp"\n'
TEST_CLOCK = b'using Clock = ahc045_probe_test::Clock;\n'


def only(src, old, new):
    if src.count(old) != 1:
        raise ValueError("anchor not unique")
    return src.replace(old, new, 1)


def attach(stock):
    data = only(stock, TOP, TOP + ADAPTER_HEADER)
    data = only(data, SEAM, ADAPTER_SEAM + SEAM)
    prefix = TAIL.rsplit(b'}\n\n#endif\n', 1)[0]
    return only(data, TAIL, prefix + ADAPTER_END + b'}\n\n#endif\n')


def test_clock(stock_or_overlay):
    if stock_or_overlay.count(CLOCK) != 1:
        raise ValueError("expected exactly one stock Clock alias")
    return only(only(stock_or_overlay, TOP, TOP + TEST_HEADER), CLOCK, TEST_CLOCK)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--base", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    p.add_argument("--mode", required=True, choices=["operational-observe", "regression-reference", "regression-observe"])
    a = p.parse_args()
    stock = a.base.read_bytes()
    if sha256(stock).hexdigest() != PIN:
        raise ValueError("pinned 62nd source does not match")
    out = attach(stock) if a.mode.endswith("observe") else stock
    if a.mode.startswith("regression"):
        out = test_clock(out)
    # The original and any existing output are never overwritten.
    with a.output.open("xb") as f:
        f.write(out)
    print(sha256(out).hexdigest(), a.mode, a.output.name)


if __name__ == "__main__":
    main()
