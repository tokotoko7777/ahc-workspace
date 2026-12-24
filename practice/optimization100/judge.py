"""固定12ケースの簡易判定。標準ライブラリのみ。Python 3.10 以上。"""

import argparse
import concurrent.futures
import importlib
from pathlib import Path
import subprocess
import tempfile
import sys

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root / "tests"))
from common import check, rng


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("number", help="001〜120 または all")
    parser.add_argument(
        "--exe", type=Path, help="自分でビルドした実行ファイル。1問だけ指定"
    )
    parser.add_argument(
        "--input", type=int, help="指定した番号の入力を標準出力へ出す。0〜11"
    )
    parser.add_argument("-j", type=int, default=1, help="同時ビルド数")
    args = parser.parse_args()
    all_tasks = args.number == "all"
    if not all_tasks and (
        not args.number.isdecimal() or not 1 <= int(args.number) <= 120
    ):
        parser.error("番号は 001〜120 または all")
    if args.j < 1 or (all_tasks and (args.exe or args.input is not None)):
        parser.error("並列数は正の整数。--exe と --input は1問だけ指定")
    if args.input is not None and not 0 <= args.input <= 11:
        parser.error("テスト番号は 0〜11")
    ids = range(1, 121) if all_tasks else [int(args.number)]

    def run(i):
        no = f"{i:03}"
        make = importlib.import_module(f"ch{(i - 1) // 10 + 1:02}").case
        if args.input is not None:
            t = args.input
            print(make(i, rng(i, t), t)[0], end="")
            return
        with tempfile.TemporaryDirectory() as temp:
            if args.exe:
                exe = args.exe.resolve()
            else:
                exe = Path(temp) / "solver"
                src = root / no / "main.cpp"
                flags = []
                if not src.is_file():
                    src = root / no / "solve.cpp"
                    flags = ["-I", str(root.parents[1])]
                subprocess.run(
                    [
                        "g++",
                        "-std=gnu++23",
                        "-O2",
                        "-Wall",
                        "-Wextra",
                        "-pedantic",
                        *flags,
                        str(src),
                        "-o",
                        str(exe),
                    ],
                    check=True,
                )
            for t in range(12):
                try:
                    inp, test = make(i, rng(i, t), t)
                    saved = root / no / "cases" / f"{t:02}.in"
                    if saved.is_file() and inp != saved.read_text(encoding="utf8"):
                        raise ValueError(
                            "固定入力と乱数生成結果が違います。Python 3.12 を使用してください"
                        )
                    p = subprocess.run(
                        [str(exe)],
                        input=inp,
                        capture_output=True,
                        text=True,
                        check=True,
                        timeout=10,
                    )
                    out = list(map(int, p.stdout.split()))
                    v = check(out, test)
                    opt = getattr(test, "opt", None)
                    base = getattr(test, "baseline", None)
                    if not args.exe:
                        if i == 69 and v > 2 * opt:
                            raise ValueError("近似保証に違反")
                        if base is not None:
                            minimize = test.minimize if i > 100 else i in {
                                1,
                                81,
                                83,
                                84,
                                85,
                                87,
                                88,
                                89,
                                90,
                                96,
                                97,
                                100,
                            }
                            if v > base if minimize else v < base:
                                raise ValueError("初期解より悪い")
                    if not all_tasks:
                        info = f"  基準 {base}" if base is not None else ""
                        if opt is not None:
                            info += f"  最適値 {opt}"
                        print(f"{no}/{t:02}  OK  値 {v}{info}", flush=True)
                except Exception as exc:
                    raise RuntimeError(f"{no}/{t:02}  NG  {exc}") from exc
            print(f"{no} PASS 12/12", flush=True)

    with concurrent.futures.ThreadPoolExecutor(max_workers=args.j) as pool:
        list(pool.map(run, ids))
    if args.input is None:
        print(f"PASS  {len(ids)} tasks / {len(ids) * 12} cases")


if __name__ == "__main__":
    main()
