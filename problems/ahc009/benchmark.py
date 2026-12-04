#!/usr/bin/env python3
"""Independently propagate arrival mass and require agreement with official vis."""
import argparse
import hashlib
import json
import math
import re
import subprocess
import time
from pathlib import Path


def score(case, actions):
    if re.fullmatch(r"[UDLR]{1,200}", actions) is None:
        raise ValueError("malformed action string")
    top, *walls = case.read_text().splitlines()
    sy, sx, gy, gx, p = top.split()
    sy, sx, gy, gx = map(int, (sy, sx, gy, gx))
    miss = float(p)
    h, v = walls[:20], walls[20:]
    delta = {"U": (-1, 0), "D": (1, 0), "L": (0, -1), "R": (0, 1)}
    alive = {(sy, sx): 1.0}
    weighted = 0.0
    for t, a in enumerate(actions, 1):
        dr, dc = delta[a]
        after = {}
        for y, x in sorted(alive):
            prob = alive[y, x]
            ny, nx = y + dr, x + dc
            blocked = not (0 <= ny < 20 and 0 <= nx < 20)
            if not blocked:
                blocked = (h[y][min(x,nx)] if dc else v[min(y,ny)][x]) == "1"
            if blocked:
                after[y,x] = after.get((y,x), 0.0) + prob
            else:
                after[ny,nx] = after.get((ny,nx), 0.0) + (1-miss)*prob
                after[y,x] = after.get((y,x), 0.0) + miss*prob
        weighted += after.pop((gy,gx), 0.0) * (401-t)
        alive = after
    return math.floor(250000 * weighted + 0.5)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    for key in ("inputs", "out", "vis", "baseline", "sweep"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--diversity", type=Path)
    a = parser.parse_args()
    cases = sorted(a.inputs.resolve().glob("*.txt"))
    out, vis = a.out.resolve(), a.vis.resolve()
    solvers = [("baseline", a.baseline.resolve()), ("sweep", a.sweep.resolve())]
    if a.diversity is not None:
        solvers.append(("diversity", a.diversity.resolve()))
    out.mkdir(parents=True, exist_ok=True)
    scratch = out/"scratch"
    scratch.mkdir(exist_ok=True)
    manifest = out/"manifest.json"
    meta = {"runner":sha(Path(__file__)), "vis":sha(vis),
            "solvers":{name:sha(path) for name,path in solvers},
            "inputs":{p.name:sha(p) for p in cases}}
    if not cases or manifest.exists() and json.loads(manifest.read_text()) != meta:
        parser.error("no inputs or stale checkpoints")
    manifest.write_text(json.dumps(meta, indent=2)+"\n")
    results = {}
    for i, case in enumerate(cases):
        for name, binary in (solvers if i%2 == 0 else solvers[::-1]):
            p = out/f"{case.stem}-{name}.json"
            if p.exists():
                row = json.loads(p.read_text())
            else:
                start = time.perf_counter()
                run = subprocess.run([binary], input=case.read_bytes(), capture_output=True,
                                     check=True, timeout=2)
                wall = time.perf_counter() - start
                if wall > 2:
                    raise TimeoutError("execution exceeded 2 seconds")
                actions = run.stdout.decode("ascii").strip()
                s = score(case, actions)
                output = scratch/"output.txt"
                output.write_text(actions+"\n")
                actual = subprocess.run([vis, case, output], cwd=scratch, capture_output=True,
                                        text=True, check=True, timeout=10)
                match = re.fullmatch(r"Score = (\d+)\s*", actual.stdout)
                if match is None or int(match[1]) != s:
                    raise ValueError(f"official disagreement: {case} {s}, {actual.stdout!r}")
                row = {"score":s, "wall":wall, "actions":actions}
                tmp = p.with_suffix(".tmp")
                tmp.write_text(json.dumps(row)+"\n")
                tmp.rename(p)
            results[name, case.name] = row
    summary = {}
    for name, _ in solvers:
        rows = [results[name,c.name] for c in cases]
        summary[name] = {"valid":len(rows), "total":sum(r["score"] for r in rows),
                          "max_wall":max(r["wall"] for r in rows)}
    summary["candidate_wins"] = sum(results["sweep",c.name]["score"] >
                                    results["baseline",c.name]["score"] for c in cases)
    if a.diversity is not None:
        summary["pair_vs_diversity_wins"] = sum(results["sweep",c.name]["score"] >
                                                results["diversity",c.name]["score"] for c in cases)
        summary["diversity_vs_base_wins"] = sum(results["diversity",c.name]["score"] >
                                                results["baseline",c.name]["score"] for c in cases)
    (out/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary))


if __name__ == "__main__":
    main()
