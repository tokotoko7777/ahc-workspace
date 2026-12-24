"""入力生成・独立採点。自分の出力を試す例は README.md を参照。"""

import sys, argparse, random, subprocess, re
from pathlib import Path


def dump(rows):
    return "".join(" ".join(map(str, r)) + "\n" for r in rows)


def read(s):
    return [list(map(int, r.split())) for r in s.strip().splitlines()]


def require(ok, reason="出力が制約を満たしていません"):
    if not ok:
        raise ValueError(reason)


def parse(out, n, end):
    t = out.split()
    require(len(t) == n, f"整数が {n} 個必要です。現在 {len(t)} 個です。")
    require(
        all(re.fullmatch("[+-]?[0-9]{1,9}", v) for v in t),
        "整数だけを空白区切りで書いてください",
    )
    a = list(map(int, t))
    require(min(a) >= 0 and max(a) < end, f"0 以上 {end - 1} 以下で指定してください")
    return a


def perm(a):
    require(sorted(a) == list(range(len(a))), "各番号を1度ずつ使ってください")


def generate(seed):
    r = random.Random(seed)

    def order():
        a, b = r.sample(range(5), 2)
        return [a, b, r.randint(12, 76), r.randint(12, 76), r.randint(1, 9)]

    return dump([[5, 168, 4]] + [order() for _ in range(168 * 4)])


def grade(inp, out):
    (k, n, m), *req = read(inp)
    seq = parse(out, n, k)
    h = [40] * k
    z = 0
    for i, v in enumerate(seq):
        h = [
            min(
                99,
                7 * u // 8 + (20 if j == v else 3 if (j - v) % k in (1, k - 1) else 0),
            )
            for j, u in enumerate(h)
        ]
        for a, b, p, q, w in req[i * m : (i + 1) * m]:
            z += w * max(0, 15 - abs(h[a] - p) - abs(h[b] - q))
    return z


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    g = p.add_mutually_exclusive_group()
    g.add_argument("--seed", type=int, default=0)
    g.add_argument("--input", type=Path)
    g = p.add_mutually_exclusive_group()
    g.add_argument("--output", type=Path)
    g.add_argument("--exe", type=Path)
    p.add_argument("--mode", type=int)
    a = p.parse_args()
    try:
        s = a.input.read_text() if a.input else generate(a.seed)
        if a.exe:
            ans = subprocess.run(
                [str(a.exe.resolve())] + ([] if a.mode is None else [str(a.mode)]),
                input=s,
                text=True,
                stdout=subprocess.PIPE,
                check=True,
            ).stdout
        elif a.output:
            ans = a.output.read_text()
        else:
            sys.stdout.write(s)
            sys.exit()
        print(grade(s, ans))
    except (ValueError, IndexError, OSError, subprocess.CalledProcessError) as e:
        sys.exit("採点できません。" + str(e))
