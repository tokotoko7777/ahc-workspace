#!/usr/bin/env python3
"""Build the synthetic-only Q20 study TU from two byte-pinned own sources."""
import argparse
from hashlib import sha256
from pathlib import Path

WIDE = "085faa5f13f8b36f4fccd93143eeeaab2c23da879883cb670e5082a65e604901"
HEADER = "dbff92fc6d54c3975f267f1e4d58db57158cffdaa38908ff3d99a383df96d88d"
BODY = b"namespace q20pool {\n"
END = b"} // namespace q20fourfixed\n"


def checked(path, expected):
    content = path.read_bytes()
    got = sha256(content).hexdigest()
    if got != expected:
        raise SystemExit(f"wrong input SHA for {path}: {got}, need {expected}")
    return content


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--wide", required=True, type=Path)
    parser.add_argument("--header", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    wide = checked(args.wide,WIDE)
    hdr = checked(args.header,HEADER)
    assert wide.count(BODY) == wide.count(END) == 1
    # Keep every byte of the old Search/Pool namespaces and the full qualified
    # header. The old main is not part of the artificial entry point.
    pinned_body = wide[wide.index(BODY):wide.index(END)+len(END)]
    here = Path(__file__).resolve().parent
    tu = (b"// Artificial Q20 exact nearest-neighbour comparison; not a submission.\n"
          b"#pragma GCC optimize(\"O3\")\n#include <bits/stdc++.h>\n\n"
          + hdr + b"\n" + pinned_body + b"\n"
          + (here/"q20_morton_cache.inc").read_bytes() + b"\n"
          + (here/"q20_morton_artificial.inc").read_bytes())
    with args.out.open("xb") as out:
        out.write(tu)
    print(sha256(tu).hexdigest(),args.out)


if __name__ == "__main__":
    main()
