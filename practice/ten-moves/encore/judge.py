"""即興六人劇の入力生成と独立採点。Python 3.10 以上、標準ライブラリのみ。"""

import argparse
from itertools import combinations
from pathlib import Path
import subprocess

pairs = list(combinations(range(6), 2))


def generate(seed, n=48, days=8):
    if not (0 <= seed < 2**32 and 1 <= days <= 8 and 1 <= n <= 48):
        raise ValueError("入力パラメータが範囲外です")
    rows = [f"{n} {days}"]
    x = seed
    for _ in range(15 * n):
        row = []
        for _ in range(n):
            x = (1664525 * x + 1013904223) & 0xFFFFFFFF
            row.append(str(1 + ((x * 100) >> 32)))
        rows.append(" ".join(row))
    return "\n".join(rows) + "\n"


def read(inp):
    a = list(map(int, inp.split()))
    n, d = a[:2]
    if not (
        1 <= n <= 48
        and 1 <= d <= 8
        and len(a) == 2 + 15 * n * n
        and all(1 <= x <= 100 for x in a[2:])
    ):
        raise ValueError("入力の形式が不正です")
    w = {p: a[2 + j * n * n : 2 + (j + 1) * n * n] for j, p in enumerate(pairs)}
    return n, d, w


def grade(inp, out):
    n, d, w = read(inp)
    it = iter(map(int, out.split()))
    seen = set()
    total = 0
    details = []
    try:
        for t in range(d):
            size = next(it)
            if not 0 <= size <= n:
                raise ValueError(f"{t + 1}夜の公演数が範囲外")
            players = set()
            for h in range(size):
                a = [next(it) for _ in range(6)]
                if min(a) < 0 or max(a) >= n:
                    raise ValueError(f"{t + 1}夜の役者番号が範囲外")
                if players.intersection(enumerate(a)):
                    raise ValueError(f"{t + 1}夜に同じ役者が再出演")
                players.update(enumerate(a))
                score = 100
                for i, j in pairs:
                    k = (i, a[i], j, a[j])
                    if k in seen:
                        score = 0
                    else:
                        score = min(score, w[i, j][a[i] * n + a[j]])
                    seen.add(k)
                total += score
                details.append((t, score))
    except StopIteration:
        raise ValueError("出力が途中で切れています") from None
    if next(it, None) is not None:
        raise ValueError("末尾に余分な出力があります")
    return total, details


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    inp = p.add_mutually_exclusive_group()
    inp.add_argument("--seed", type=int, default=0)
    inp.add_argument("--input", type=Path)
    act = p.add_mutually_exclusive_group()
    act.add_argument("--output", type=Path)
    act.add_argument("--exe", type=Path)
    args = p.parse_args()
    s = args.input.read_text() if args.input else generate(args.seed)
    if not args.output and not args.exe:
        print(s, end="")
    else:
        out = (
            args.output.read_text()
            if args.output
            else subprocess.check_output(
                [args.exe.resolve()], input=s, text=True, timeout=15
            )
        )
        z, a = grade(s, out)
        print("score", z, "shows", len(a), "scored", sum(x > 0 for t, x in a))
