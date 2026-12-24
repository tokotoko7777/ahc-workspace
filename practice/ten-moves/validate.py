"""保存済みの入力、採点、二手、出力ファイルのハッシュを点検する。"""

from bench import ROOT, grader, LETTERS
from why import explain
import json, csv, hashlib


def validate():
    table = {}
    with (ROOT / "results.csv").open() as f:
        for r in csv.DictReader(f):
            table[r["task"], int(r["seed"]), int(r["mode"])] = r
    assert len(table) == 520
    wins = more = total = checks = 0
    for a in LETTERS:
        m = grader(a)
        found = 0
        for seed in [0, *range(1000, 1012)]:
            d = ROOT / "data" / a / str(seed)
            s = (d / "input.txt").read_text()
            assert m.generate(seed) == s
            p = json.loads((d / "probe.json").read_text())
            scores = []
            for mode in range(4):
                raw = (d / f"{mode}.txt").read_bytes()
                row = table[a, seed, mode]
                assert hashlib.sha256(raw).hexdigest() == row["sha256"]
                z = m.grade(s, raw.decode())
                assert z == int(row["score"])
                if mode:
                    assert p["count"] == int(row["last_sweep"])
                    checks += p["count"]
                scores.append(z)
            assert scores == sorted(scores)
            if seed:
                wins += scores[2] > scores[1]
                more += scores[3] > scores[2]
            if "p" not in p:
                continue
            found += 1
            x = list(map(int, (d / "1.txt").read_text().split()))
            for patch, diff in zip([p["p"], p["q"], p["p"] + p["q"]], p["delta"]):
                y = x[:]
                for i, v in patch:
                    y[i] = v
                assert m.grade(s, " ".join(map(str, y))) == scores[1] + diff
            assert max(p["delta"][:2]) < 0 < p["delta"][2]
            explain(a, s, x, p)
        print(a, "ok", found, "pairs")
        assert found > 0
        total += found
    print(
        "520 outputs,",
        checks,
        "one-move candidates,",
        wins,
        "and",
        more,
        "wins,",
        total,
        "pairs",
    )
    assert (checks, wins, more, total) == (2103984, 119, 104, 93)


if __name__ == "__main__":
    validate()
