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
    sizes = [1, 5, 11, 17, 23, 29, 35]
    rows = [[len(sizes)], sizes, [50, 0, 0]]
    for i, h in enumerate(sizes[1:], 1):
        avg = sum(sizes[i:]) * 5.5 / h
        for a in sorted(r.sample(range(101), h)):
            rows.append([a, r.randint(2, 9), round(avg * r.uniform(0.76, 1.35))])
    return dump(rows)


def grade(inp, out):
    _, sizes, *data = read(inp)
    n = len(data)
    a = [-1] + parse(out, n - 1, n)
    load = [v for _, v, _ in data]
    loss = 0
    for r in range(len(sizes) - 1, 0, -1):
        l = sum(sizes[:r])
        for i in range(l, l + sizes[r]):
            j = a[i]
            require(l - sizes[r - 1] <= j < l, f"節点 {i} の接続先は直前の段に限ります")
            load[j] += load[i]
            loss += (
                4 * abs(data[i][0] - data[j][0])
                + 15 * max(0, load[i] - data[i][2]) ** 2
            )
    return -loss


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
