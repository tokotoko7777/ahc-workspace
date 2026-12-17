#!/usr/bin/env python3
"""Audit saved synthetic trace rows without originating moves or importing the two replayers."""
import collections
import csv
import gzip
import hashlib
import json
from pathlib import Path
import sys

D = {"R": (0, 1), "L": (0, -1), "U": (-1, 0), "D": (1, 0)}


def must(v, detail):
    if not v:
        raise ValueError(detail)


def main(p):
    with (p / "summary.json").open() as doc:
        s = json.load(doc)
    stub = p / "events.jsonl"
    text = stub.open("rt", encoding="utf-8") if stub.exists() else gzip.open(str(stub) + ".gz", "rt", encoding="utf-8")
    trace, state, returned, counts, rejects = {}, {}, {}, collections.Counter(), []
    with text:
        for i, line in enumerate(text, 1):
            a = json.loads(line)
            key = (a["case"], a["trace"])
            kind = a["status"]
            counts[kind] += 1
            if kind == "begin":
                must(key not in trace and a["step"] == 0, ("begin", i))
                st = {(y, x): v for y, x, v in a["towers"]}
                state[key] = st
                returned[key] = set()
                universe = sorted(t for seq in st.values() for t in seq)
                trace[key] = [0, set(map(tuple, a["floor"])), {(y, x): name for y, x, name in a["nests"]}, universe]
            else:
                before_n, floor, nests, _ = trace[key]
                st = state[key]
                y, x, k, d, dis = a["op"]
                ry, rx = D[d]
                src, dst = (y, x), (y + ry * dis, x + rx * dis)
                path = [[y + ry * n, x + rx * n] for n in range(1, dis + 1)]
                must(src in floor and all(tuple(xy) in floor for xy in path), ("floor", i))
                u, v = st.get(src, []), st.get(dst, [])
                must(0 <= k < len(u) and 1 <= dis <= k + 1, ("distance", i))
                carried = u[k:][::-1]
                raw = len(carried) + len(v)
                if kind == "refused":
                    must(a["step"] == before_n and a["reason"] == f"capacity:{raw}" and raw == 9, ("refused", i))
                    rejects.append((raw, nests.get(dst, ""), a["case"]))
                else:
                    must(kind == "legal" and a["step"] == before_n + 1 and a["path"] == path, ("step", i))
                    must(a["before"] == [u, v] and a["carried"] == carried and a["height_before_home"] == raw <= 8, ("load", i))
                    after, ret = [], []
                    for pos, tower in ((src, u[:k]), (dst, v + carried)):
                        for j in range(len(tower) - 1, -1, -1):
                            if tower[j][0] != nests.get(pos):
                                break
                            ret += [tower[j]]
                            tower = tower[:-1]
                        after += [tower]
                        if tower:
                            st[pos] = tower
                        else:
                            st.pop(pos, None)
                    must(a["after"] == after and a["delivered"] == ret, ("home", i))
                    returned[key].update(ret)
                    trace[key][0] += 1
            st, done = state[key], returned[key]
            canonical = [[*pos, st[pos]] for pos in sorted(st)]
            body = json.dumps([canonical, sorted(done)], separators=(",", ":")).encode()
            must(a["state"] == hashlib.sha256(body).hexdigest(), ("hash", i))
            must(sorted(list(done) + [t for seq in st.values() for t in seq]) == trace[key][3], ("IDs", i))
    with (p / "arm_slots.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    arms = collections.defaultdict(list)
    for r in rows:
        arms[r["case"], r["arm"]].append(int(r["slot"]))
    must(len(arms) == 20 and all(sorted(v) == list(range(4)) for v in arms.values()), "slot denominator")
    must(len(rows) == s["candidate_slots"] == 80 and len(trace) == counts["begin"] == 16, "summary shape")
    must(sum(counts.values()) == s["replay_log_rows"] and counts["legal"] == s["legal_transitions"] == 1092
         and counts["refused"] == s["rejected_transitions"] == 2, "row counts")
    must(rejects == [(9, "", "over-capacity"), (9, "B", "over-capacity")], "both capacity controls")
    expected = {("positive", "old-split-witness"): 98, ("positive", "park-witness"): 96,
                ("no-pocket", "old-split-witness"): 98, ("long-detour", "old-split-witness"): 78,
                ("long-detour", "forced-detour-witness"): 80}
    for key, full in expected.items():
        must(trace[key][0] == full and not state[key], ("terminal", key))
    for name, r in s["cases"].items():
        ref = r["small_count_oracle"]
        must(all(x["first"]["status"] != "capped" for x in ref.values()), ("reduced", name))
        must(set(ref) == {"whole/0/AB", "whole/1/BA", "split/0/AB", "split/1/BA"}, ("slots", name))
    print(f"saved-only audit pass: {len(trace)} traces, {counts['legal']} legal and {counts['refused']} refused; {len(rows)} slots")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
