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


import heapq


def generate(seed):
    r = random.Random(seed)
    return dump(
        [[14, 32, 7]]
        + [[r.randrange(8), r.randint(1, 8), r.randint(1, 15)] for _ in range(196)]
    )


def grade(inp, out):
    (w, k, h), *land = read(inp)
    n = w * w
    u = set(parse(out, k, n))
    require(len(u) == k, "同じマスを2回かさ上げできません")
    bed = [a + h * (i in u) for i, (a, b, c) in enumerate(land)]
    level = [99] * n
    heap = []
    for i in range(n):
        if i // w in (0, w - 1) or i % w in (0, w - 1):
            level[i] = bed[i]
            heapq.heappush(heap, (level[i], i))
    while heap:
        q, i = heapq.heappop(heap)
        if q != level[i]:
            continue
        for j in (i - 1, i + 1, i - w, i + w):
            if 0 <= j < n and abs(i % w - j % w) <= 1 and max(q, bed[j]) < level[j]:
                level[j] = max(q, bed[j])
                heapq.heappush(heap, (level[j], j))
    return sum(v for i, (_, m, v) in enumerate(land) if m <= level[i] - bed[i] <= m + 1)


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
