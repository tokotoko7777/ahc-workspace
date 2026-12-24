"""bench.py の出力から局所性を点検し、単独で悪化する二手の改善例を探す。"""

import sys, os, subprocess as sp, json, csv
from pathlib import Path
from bench import ROOT, grader

base = Path(sys.argv[1] if len(sys.argv) > 1 else "reproduction").resolve()
cache = base / "bin"
cache.mkdir(exist_ok=True)
results = list(csv.DictReader((base / "results.csv").open()))
for a in sorted(set(r["task"] for r in results)):
    m = grader(a)
    out = cache / a
    sp.run(
        [
            "g++",
            "-std=gnu++23",
            "-O2",
            f"-DCASE_{a}",
            f'-DTASK_FILE="{a}/main.cpp"',
            str(ROOT / "probe.cpp"),
            "-o",
            str(out),
        ],
        check=True,
    )
    for row in results:
        if row["task"] != a or row["mode"] == "0":
            continue
        d = base / a / row["seed"]
        inp = (d / "input.txt").read_text()
        ans = (d / (row["mode"] + ".txt")).read_text()
        env = dict(os.environ)
        env.pop("ONLY_ONE", None)
        if row["mode"] != "1":
            env["ONLY_ONE"] = "1"
        lines = sp.run(
            [str(out)],
            input=inp + "\n" + ans,
            env=env,
            capture_output=True,
            check=True,
            text=True,
        ).stdout.splitlines()
        z, count, ties = map(int, lines[0].split())
        assert z == int(row["score"]) == m.grade(inp, ans) and count == int(
            row["last_sweep"]
        )
        if row["mode"] != "1":
            continue
        data = {"count": count, "ties": ties}
        if len(lines) > 1:
            e, f, last = [list(map(int, t.split())) for t in lines[1:]]

            def change(a):
                return [[i, j] for i, j in zip(a[1::2], a[2::2])]

            p, q = change(e), change(f)
            assert e[0] < 0 and f[0] < 0 and last[0] > 0
            for patch, gain in [(p, e[0]), (q, f[0]), (p + q, last[0])]:
                b = ans.split()
                for i, j in patch:
                    b[i] = str(j)
                assert m.grade(inp, " ".join(b)) == z + gain
            data.update(p=p, q=q, delta=[e[0], f[0], last[0]])
        (d / "probe.json").write_text(json.dumps(data) + "\n")
        print(a, row["seed"], count, ties, data.get("delta", "none"), flush=True)
