#!/usr/bin/env python3
"""Frozen arithmetic claims and shape checks over independently matched TSV."""
from collections import Counter
from pathlib import Path
import sys


def main(path):
    rows = [x.split("\t") for x in Path(path).read_text().splitlines()]
    count = Counter(x[0] for x in rows)
    assert count == {"LEMMA": 6, "CASE": 18, "PLAN": 83, "PLAY": 264, "ARM": 72, "CHECK": 18}, count
    lemma = {name: tuple(map(int, x)) for ty, name, *x in rows if ty == "LEMMA"}
    cases = {(f, int(b)): tuple(map(int, x)) for ty, f, b, *x in rows if ty == "CASE"}
    assert len(cases) == len({(x[1], x[2]) for x in rows if x[0] == "CHECK"}) == 18
    assert sum(x[0] for x in cases.values()) == 66
    assert cases["six", 1][1] == 10 and cases["eight", 2][1] == cases["eight", 3][1] == 280

    arm = {(f, int(b), name): (q, int(v), int(used))
           for ty, f, b, name, q, v, used in (x for x in rows if x[0] == "ARM")}
    plan = {(f, int(b), q): (status, int(soft), None if hard == "_" else int(hard), fall,
                              int(leaves), None if n == "_" else int(n),
                              None if old == "_" else int(old), None if nu == "_" else int(nu))
            for ty, f, b, q, status, soft, hard, fall, leaves, n, old, nu in (x for x in rows if x[0] == "PLAN")}
    play = {(x[1], int(x[2]), x[3], int(x[4])): x[5:] for x in rows if x[0] == "PLAY"}
    assert len(arm) == count["ARM"] and len(plan) == count["PLAN"] and len(play) == count["PLAY"]
    assert all(int(x[-1]) <= b for (_, b, _, _), x in play.items())

    assert arm["six", 1, "FIXED"] == ("_", 81, 2)
    assert arm["six", 1, "GEO_EAGER"] == ("7", 82, 2)
    assert arm["six", 1, "GEO_SAFE"] == ("_", 81, 2)
    assert arm["six", 1, "CERT"] == ("11", 77, 2)
    assert plan["six", 1, "63"][:3] == ("OK", 81, 82)
    assert plan["six", 1, "11"][-3:] == (2, 81, 2)
    assert [int(play["six", 1, "CERT", w][-2]) for w in range(2)] == [41, 36]
    assert plan["six", 1, "7"][1] == plan["six", 1, "11"][1] == 77

    assert arm["credit", 1, "FIXED"] == arm["credit", 1, "GEO_SAFE"] == ("_", 80, 0)
    assert arm["credit", 1, "CERT"] == ("63", 8, 2)
    assert plan["credit", 1, "63"][-3:] == (2, 80, 2)
    assert arm["credit", 2, "CERT"] == ("_", 8, 4)
    assert plan["credit", 2, "_"][1] == plan["credit", 2, "63"][1] == 8

    for x in ("49", "50"):
        assert plan["parity", 2, x][:3] == ("OK", 56, 56)
    assert plan["parity", 2, "49,50"][:3] == plan["parity", 2, "7"][:3] == ("OK", 44, 44)
    assert plan["parity", 2, "49,50"][5] == 8
    assert plan["parity", 2, "7"][5] == 4
    assert plan["parity_reserve", 2, "49,50"][:3] == ("NO_SAFE", 128, None)
    assert plan["parity_reserve", 2, "7"][:3] == ("OK", 128, 128)
    assert plan["parity_reserve", 3, "49,50"][5] == 24
    assert plan["parity_reserve", 3, "7"][5] == 16
    assert arm["parity_reserve", 2, "FIXED"] == ("_", 152, 8)
    assert arm["parity_reserve", 2, "CERT"] == ("7", 128, 16)

    assert plan["guard", 2, "63"][:3] == ("NO_SAFE", 8, 8)
    assert plan["guard", 2, "7"][0] == "OK"
    assert any(v[0] > v[1] > 0 for v in lemma.values())
    checks = [tuple(map(int, x[3:])) for x in rows if x[0] == "CHECK"]
    principal = tuple(sum(x[j] for x in checks) for j in range(5))
    assert principal[2] > principal[1] > 0 and principal[3] > 0 and principal[4] > 0
    assert tuple(sum(x[j] for x in lemma.values()) for j in range(3))[2] > 0

    print(f"shape cases={count['CASE']} plans={count['PLAN']} legal_full_replays={count['PLAY']} "
          f"fixture_world_rows={sum(x[0] for x in cases.values())}")
    print("six_b1 FIXED=81/2 GEO_EAGER=82/2 GEO_SAFE=81/2 CERT=77/2 actual_questions_each=1")
    print("credit_b1 geometry=40 CERT=4; forced_old_same_query=40 actual_questions_each=1")
    print("parity single=14 pair=11/2-queries mixed=11/1-query")
    print("parity_reserve_b2 pair=NO_SAFE mixed=16/2-total-queries; old=19/1-total-query")
    print("guard_b2 panel_hard=4 BUT_NO_SAFE worst_reply_uncovered_before_ask")
    print("lemma_proper_subsets checks/connected/substantive:",
          *(sum(x[j] for x in lemma.values()) for j in range(3)))
    print("stop_cuts actual_prefixes arbitrary_prefixes unseen_full_replies unsafe_finite_only:", *principal)


if __name__ == "__main__":
    main(sys.argv[1])
