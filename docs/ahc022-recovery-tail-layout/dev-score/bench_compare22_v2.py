#!/usr/bin/env python3
"""Serial matched-arm scoring for a pre-frozen AHC022 manifest.

Every arm runs under the same core, limit, fixed input bytes and cyclic order.
The library benchmark's official tester and independent score replay both run.
Do not deduplicate equal binaries: each measurement is a fresh execution.
"""
import argparse
import csv
import fcntl
import importlib.util
import json
import os
from pathlib import Path

def main():
    p = argparse.ArgumentParser(description=__doc__)
    for k in ("audit", "tools", "manifest", "inputs", "out", "lock"):
        p.add_argument(f"--{k}", type=Path, required=True)
    p.add_argument("--cpu", type=int, required=True)
    p.add_argument("--arm", action="append", required=True, help="label=path")
    p.add_argument("--live", action="store_true", help="Also run the independent live judge")
    a = p.parse_args()
    spec = importlib.util.spec_from_file_location("official_audit", a.audit.resolve())
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    os.sched_setaffinity(0, {a.cpu})
    arms = [(label, Path(path).resolve()) for label, path in
            (s.split("=", 1) for s in a.arm)]
    labels = [label for label, _ in arms]
    assert len(arms) >= 2 and len(set(labels)) == len(labels)
    assert all(label and label.replace("-", "").replace("_", "").isalnum() for label in labels)
    for _, exe in arms:
        assert exe.is_file() and os.access(exe, os.X_OK), exe
    with a.manifest.open() as f:
        rows = list(csv.DictReader(f))
    assert rows and len(set(r["file"] for r in rows)) == len(rows)
    assert len(set(r["input_sha256"] for r in rows)) == len(rows)
    frozen = []
    for r in rows:
        fn = Path(r["file"])
        assert fn.name == r["file"], fn
        raw = (a.inputs / fn.with_suffix(".txt")).read_bytes()
        assert m.digest(raw) == r["input_sha256"], r
        assert tuple(map(int, raw.splitlines()[0].split())) == tuple(int(r[k]) for k in ("L","N","S")), r
        frozen.append((r, raw))
    a.out.mkdir(exist_ok=False)
    provenance = dict(cpu=a.cpu, audit=m.digest(a.audit.read_bytes()),
                      manifest=m.digest(a.manifest.read_bytes()), live=a.live,
                      tester=m.digest((a.tools / "target/release/tester").read_bytes()),
                      arms={k:m.digest(v.read_bytes()) for k,v in arms})
    (a.out / "provenance.json").write_text(json.dumps(provenance, indent=2)+"\n")
    with a.lock.open("a") as lock, (a.out / "results.csv").open("x") as f:
        fcntl.flock(lock, fcntl.LOCK_EX)
        w = None
        for i, (r, raw) in enumerate(frozen):
            start = i % len(arms)
            for label, exe in arms[start:] + arms[:start]:
                o, s, _, wall = m.official(a.tools.resolve(), exe, raw)
                fpath = a.out / f"{Path(r['file']).stem}.{label}.log"
                fpath.write_bytes(o)
                live_wall, live_same = "", ""
                live_metrics = {f"live_{key}": "" for key in m.COUNTS}
                if a.live:
                    lo, live_wall = m.independent_live(exe, raw)
                    live_same = lo == o
                    live_data, _ = m.validate(raw, lo)
                    live_metrics = {f"live_{key}": live_data[key] for key in m.COUNTS}
                    (a.out / f"{Path(r['file']).stem}.{label}.live.log").write_bytes(lo)
                row = dict(r, arm=label, wall=wall, live_wall=live_wall,
                           live_same=live_same, output_sha256=m.digest(o), **live_metrics, **s)
                if w is None:
                    w = csv.DictWriter(f, fieldnames=list(row), lineterminator="\n")
                    w.writeheader()
                w.writerow(row)
                f.flush()
            print(r["file"], "checked", flush=True)

if __name__ == "__main__":
    main()
