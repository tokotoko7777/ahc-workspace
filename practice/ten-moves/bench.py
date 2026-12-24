"""練習帳の固定仕事量の解を再生成する。保存先の既定は新規フォルダ reproduction。"""

from pathlib import Path
import sys, subprocess as sp, importlib.util, csv, time, argparse, hashlib

ROOT = Path(__file__).resolve().parent
LETTERS = "ABCDEFGHIJ"


def grader(a):
    spec = importlib.util.spec_from_file_location("judge", ROOT / a / "judge.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def run(a, seeds, base):
    judge = grader(a)
    sol = base / (a + ".bin")
    sp.run(
        [
            "g++",
            "-std=gnu++23",
            "-O2",
            "-Wall",
            "-Wextra",
            str(ROOT / a / "main.cpp"),
            "-o",
            str(sol),
        ],
        check=True,
    )
    for z, seed in enumerate(seeds):
        s = judge.generate(seed)
        d = base / a / str(seed)
        d.mkdir(parents=True, exist_ok=True)
        (d / "input.txt").write_text(s)
        scores = {}
        for m in [0, 1, 2, 3] if z % 2 == 0 else [3, 2, 1, 0]:
            t = time.perf_counter()
            ans = sp.run(
                [str(sol), str(m)],
                input=s,
                text=True,
                capture_output=True,
                check=True,
                timeout=30,
            )
            dt = round((time.perf_counter() - t) * 1000, 2)
            val, checks = map(int, ans.stderr.split())
            assert val == judge.grade(s, ans.stdout), (a, seed, m)
            for bad in (
                "",
                ans.stdout + " 0",
                "-1 " + " ".join(ans.stdout.split()[1:]),
            ):
                try:
                    judge.grade(s, bad)
                except ValueError:
                    pass
                else:
                    raise AssertionError("invalid output accepted")
            (d / f"{m}.txt").write_text(ans.stdout)
            scores[m] = val
            yield [
                a,
                seed,
                m,
                val,
                checks,
                dt,
                hashlib.sha256(ans.stdout.encode()).hexdigest(),
            ]
        assert list(map(scores.get, range(4))) == sorted(scores.values())
        print(a, seed, *map(scores.get, range(4)), flush=True)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("letters", nargs="?", default=LETTERS)
    p.add_argument("--out", type=Path, default=Path("reproduction"))
    p.add_argument("--seeds", nargs="+", type=int, default=[0, *range(1000, 1012)])
    args = p.parse_args()
    base = args.out.resolve()
    base.mkdir(exist_ok=False, parents=True)
    with (base / "results.csv").open("w", newline="") as f:
        c = csv.writer(f, lineterminator="\n")
        c.writerow(
            ["task", "seed", "mode", "score", "last_sweep", "elapsed_ms", "sha256"]
        )
        for a in args.letters:
            assert a in LETTERS
            for row in run(a, args.seeds, base):
                c.writerow(row)
                f.flush()
