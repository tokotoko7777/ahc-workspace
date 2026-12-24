"""第1夜の41組と47組の交換。過去の解と同じ採点器で全8夜を再計算。"""

from pathlib import Path
from judge import grade
import json

d = Path(__file__).parent / "data" / "1006"
inp = (d / "input.txt").read_text()
out = (d / "main.txt").read_text()
a = []
for mask in range(4):
    t = [list(map(int, line.split())) for line in out.splitlines()]
    for i in range(2):
        j = 4 + i
        if mask >> i & 1:
            t[41][j], t[47][j] = t[47][j], t[41][j]
    s = "\n".join(" ".join(map(str, row)) for row in t) + "\n"
    total, p = grade(inp, s)
    a.append(dict(casts=[t[41], t[47]], points=[p[40][1], p[46][1]], total=total))
    if mask == 3:
        (Path(__file__).parent / "after.txt").write_text(s)
print(json.dumps(a))
