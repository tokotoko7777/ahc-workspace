#!/usr/bin/env python3
"""One-shot audit of two owner-authorized, already-used AHC056 development bundles."""
import csv
import datetime as dt
import fcntl
import hashlib
import io
import json
import os
import re
import stat
import sys
import tarfile
from collections import Counter, deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "result"
ORDERS = ("U", "D", "L", "R")
DIR_INDEX = {d: i for i, d in enumerate((*ORDERS, "S"))}
DELTAS = ((-1, 0), (1, 0), (0, -1), (0, 1))
EXPECTED_ROSTER = "f0b2b178292408bb03426b4b0edb6ac1895b31f713a4cbca44a3905aac248a1d"
OLD_SOURCE = "f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d"
LOCK_ID = (65040, 1222241)
PACKS = {
    "stationary-probe/probe": (
        "ahc056-stationary-probe-raw-20261217.tar.gz", 137288,
        "4fabd8b7c2545786359901e036ef4f5a1f5652c6132d5ec70dabf1e0d09768ec",
        "ahc056-stationary-probe-raw", 12,
    ),
    "slack-route/probe": (
        "ahc056-slack-route-raw-20261217.tar.gz", 626044,
        "2dc5203e5b6e8150ef70349c6d398ac9a4bb3bff8723e9130c45869dbf08fa78",
        "ahc056-slack-route-raw", 8,
    ),
}
SHA = re.compile(r"[0-9a-f]{64}")
CAP = 2 * 1024 * 1024  # larger than the complete pinned compressed sources
COUNT_KEYS = (
    "old_visits", "old_unique_cells", "eligible_visits", "eligible_unique_cells",
    "interior_only_visits", "border_only_visits", "both_kind_visits",
    "pairs", "interior_pairs", "border_pairs",
    "old_wall_stops", "old_S_stops",
    *[f"{nature}_{d}" for nature in ("I_inner", "I_border", "J") for d in ORDERS],
)
META_FIELDS = (
    "cohort", "file", "seed", "status", "reason",
    "expected_input_sha256", "observed_input_sha256",
    "expected_stdout_sha256", "observed_stdout_sha256",
    "expected_move_sha256", "observed_move_sha256",
    "T", "expected_X", "observed_X", "expected_steps", "observed_steps",
    "expected_visits", "expected_free_T", "observed_free_T",
)
INPUT_FIELDS = (
    "cohort", "file", "seed", "input_member", "input_sha256", "old_source_sha256",
    "stdout_member", "stdout_sha256", "old_motion_sha256",
    "N", "K", "T", "X", "base_steps", "free_T_minus_base",
)


class AuditError(Exception):
    pass


def need(condition, message):
    if not condition:
        raise AuditError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def event_now():
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="microseconds")


def jsonwrite(path, obj):
    with path.open("x", encoding="utf-8", newline="\n") as fp:
        fp.write(json.dumps(obj, indent=2, ensure_ascii=True, sort_keys=True) + "\n")


def nofollow(path):
    fd = os.open(path, os.O_RDONLY | os.O_CLOEXEC | os.O_NOFOLLOW)
    if not stat.S_ISREG(os.fstat(fd).st_mode):
        os.close(fd)
        raise AuditError("not_a_regular_file")
    return fd


def read_roster():
    required = {"PROTOCOL.md", "ROSTER.csv", "run.py", "readback.py"}
    lines = (ROOT / "PRE_RUN_SHA256SUMS").read_text(encoding="utf-8").splitlines()
    proof = {}
    for line in lines:
        sha, sep, name = line.partition("  ")
        need(sep and SHA.fullmatch(sha) and name in required and name not in proof, "freeze_manifest")
        proof[name] = sha
        need(digest((ROOT / name).read_bytes()) == sha, "freeze_member")
    need(set(proof) == required and proof["ROSTER.csv"] == EXPECTED_ROSTER, "freeze_mismatch")
    rd = csv.DictReader(io.StringIO((ROOT / "ROSTER.csv").read_text(encoding="ascii")))
    need(tuple(rd.fieldnames or ()) == INPUT_FIELDS, "roster_fields")
    roster = list(rd)
    index = 0
    for group, (_, _, _, _, denom) in PACKS.items():
        for j in range(denom):
            r = roster[index]
            index += 1
            f = f"{j:04d}"
            need(r["cohort"] == group and r["file"] == f and r["old_source_sha256"] == OLD_SOURCE, "roster_row")
            need(r["input_member"] == f"input/probe/{f}.txt"
                 and r["stdout_member"] == f"output/probe/{f}.base.out", "roster_members")
            need(0 <= int(r["seed"]) < 2**64 and all(SHA.fullmatch(r[x]) for x in
                 ("input_sha256", "stdout_sha256", "old_motion_sha256")), "roster_sha_seed")
            t, x, step, slack = [int(r[k]) for k in ("T", "X", "base_steps", "free_T_minus_base")]
            need(1 < x == step <= t and slack == t-step and slack >= 2, "roster_slack")
    need(index == len(roster) == 20 and len({r["seed"] for r in roster}) == 20, "roster_size")
    return roster, proof


def archive_read(directory, group, roster):
    filename, want_bytes, want_sha, prefix, _ = PACKS[group]
    permitted = sorted({row[k] for row in roster for k in ("input_member", "stdout_member")})
    target = {f"{prefix}/{p}": p for p in permitted}
    diag = {
        "expected_bytes": want_bytes, "expected_sha256": want_sha,
        "archive_name": filename, "logical_prefix": prefix, "permitted_members": len(target),
        "observed_bytes": None, "observed_sha256": None, "status": "UNAVAILABLE",
    }
    failures = {}
    found = {}
    try:
        with os.fdopen(nofollow(directory / filename), "rb") as fp:
            diag["observed_bytes"] = os.fstat(fp.fileno()).st_size
            need(diag["observed_bytes"] == want_bytes, "archive_size")
            hh = hashlib.sha256()
            for chunk in iter(lambda: fp.read(65536), b""):
                hh.update(chunk)
            diag["observed_sha256"] = hh.hexdigest()
            need(diag["observed_sha256"] == want_sha, "archive_sha")
            fp.seek(0)
            with tarfile.open(fileobj=fp, mode="r:gz") as tar:
                headers = {}
                for member in tar:  # records headers, not unrelated member contents
                    if member.name in target:
                        headers.setdefault(member.name, []).append(member)
                for name, p in target.items():
                    hs = headers.get(name, [])
                    if len(hs) != 1:
                        failures[p] = "member_missing" if not hs else "member_name_duplicate"
                        continue
                    member = hs[0]
                    if member.type not in (tarfile.REGTYPE, tarfile.AREGTYPE) or not (0 < member.size <= CAP):
                        failures[p] = "member_type_or_size"
                        continue
                    reader = tar.extractfile(member)
                    if reader is None:
                        failures[p] = "member_not_readable"
                        continue
                    with reader:
                        data = reader.read(CAP+1)
                    if len(data) != member.size:
                        failures[p] = "member_length"
                        continue
                    found[p] = data
        diag["status"] = "SIGNED_ARCHIVE_MATCH"
    except (AuditError, OSError, tarfile.TarError, EOFError) as e:
        code = str(e) if isinstance(e, AuditError) else f"archive_{type(e).__name__}"
        failures = {p: code for p in permitted}
        found.clear()
        diag["reason"] = code
    diag["members_read"] = len(found)
    diag["missing_or_unusable_members"] = len(failures)
    return found, failures, diag


def read_board(data, row):
    lines = data.decode("ascii").splitlines()
    n, k, t = tuple(map(int, lines[0].split()))
    need((n, k, t) == tuple(int(row[x]) for x in ("N", "K", "T")), "header_metadata")
    need(2 <= n and 2 <= k <= n*n and t > 0 and len(lines) == 2*n+k, "board_shape")
    horiz = lines[1:n+1]
    vert = lines[n+1:2*n]
    need(all(len(x) == n-1 and set(x) <= {"0", "1"} for x in horiz)
         and all(len(x) == n and set(x) <= {"0", "1"} for x in vert), "walls_shape")
    arcs = [[-1]*4 for _ in range(n*n)]
    for y, line in enumerate(horiz):
        for x, wall in enumerate(line):
            if wall == "0":
                u = y*n+x
                arcs[u][2+1] = u+1
                arcs[u+1][2] = u
    for y, line in enumerate(vert):
        for x, wall in enumerate(line):
            if wall == "0":
                u = y*n+x
                arcs[u][1] = u+n
                arcs[u+n][0] = u
    goals = []
    for s in lines[2*n:]:
        y, x = map(int, s.split())
        need(0 <= y < n and 0 <= x < n, "goal_domain")
        goals.append(y*n+x)
    need(len(goals) == k, "goal_count")
    return n, t, arcs, goals


def true_mandatory_length(arcs, goals):
    total = 0
    for first, last in zip(goals, goals[1:]):
        ds = [-1]*len(arcs)
        ds[first] = 0
        q = deque([first])
        while ds[last] < 0 and q:
            u = q.popleft()
            for v in arcs[u]:
                if v >= 0 and ds[v] < 0:
                    ds[v] = ds[u]+1
                    q.append(v)
        need(ds[last] >= 0, "unreachable_target")
        total += ds[last]
    return total


def read_program(out, n, t):
    lines = out.decode("ascii").splitlines()
    c, q, m = tuple(map(int, lines[0].split()))
    need(1 <= c <= n**4 and 1 <= q <= n**4 and 0 <= m <= t, "program_header")
    need(len(lines) == n+1+m, "program_line_count")
    colors = []
    for s in lines[1:n+1]:
        z = [int(x) for x in s.split()]
        need(len(z) == n and all(0 <= a < c for a in z), "initial_colors")
        colors.extend(z)
    rules = {}
    for s in lines[n+1:]:
        a, b, x, y, d = s.split()
        a, b, x, y = map(int, (a, b, x, y))
        key = (a, b)
        need(0 <= a < c and 0 <= x < c and 0 <= b < q and 0 <= y < q
             and d in DIR_INDEX and key not in rules, "rule_domain_or_duplicate")
        rules[key] = (x, y, DIR_INDEX[d])
    return colors, rules


def replay(data, out, row):
    n, t, arcs, goals = read_board(data, row)
    shortest = true_mandatory_length(arcs, goals)
    need(shortest == int(row["X"]), "shortest_mismatch")
    colors, rules = read_program(out, n, t)
    state, u, target = 0, goals[0], 1
    events = []
    directs_moved_by_key = [set() for _ in ORDERS]
    wall_stops = s_stops = 0
    for i in range(t):
        key = colors[u], state
        need(key in rules, "undefined_rule_before_goal")
        nc, ns, direction = rules[key]
        v = arcs[u][direction] if direction < 4 else -1
        events.append((u, direction))
        colors[u], state = nc, ns
        if direction == 4:
            s_stops += 1
        elif v < 0:
            wall_stops += 1
        else:
            directs_moved_by_key[direction].add(key)
            u = v
        if u == goals[target]:
            target += 1
            if target == len(goals):
                break
    steps = len(events)
    return shortest, steps, arcs, events, directs_moved_by_key, wall_stops, s_stops, target == len(goals)


def compute_geometry(arcs, events, directions, n, wall_stops, s_stops):
    inner, border, donor = [0]*4, [0]*4, [len(x) for x in directions]
    nodes, eligible_nodes = set(), set()
    any_visit = inside_only = outside_only = both = direct_pairs = 0
    for u, _ in events[1:]:
        nodes.add(u)
        uy, ux = divmod(u, n)
        inside_ok = outside_ok = False
        for d, (dy, dx) in enumerate(DELTAS):
            if arcs[u][d] >= 0:
                continue
            is_inside = 0 <= uy+dy < n and 0 <= ux+dx < n
            if is_inside:
                inner[d] += 1
                inside_ok |= donor[d] > 0
            else:
                border[d] += 1
                outside_ok |= donor[d] > 0
            direct_pairs += donor[d]
        if inside_ok or outside_ok:
            eligible_nodes.add(u)
            any_visit += 1
        if inside_ok and outside_ok:
            both += 1
        elif inside_ok:
            inside_only += 1
        elif outside_ok:
            outside_only += 1
    inner_pairs = sum(i*j for i, j in zip(inner, donor))
    border_pairs = sum(i*j for i, j in zip(border, donor))
    need(direct_pairs == inner_pairs + border_pairs and any_visit == inside_only + outside_only + both,
         "duplicated_geometry_formulas_disagree")
    values = [len(events)-1, len(nodes), any_visit, len(eligible_nodes),
              inside_only, outside_only, both, direct_pairs, inner_pairs, border_pairs,
              wall_stops, s_stops, *inner, *border, *donor]
    return dict(zip(COUNT_KEYS, values))


def measure(row, members, failures):
    result = {
        "cohort": row["cohort"], "file": row["file"], "seed": row["seed"],
        "status": "UNKNOWN", "reason": "",
        "expected_input_sha256": row["input_sha256"], "expected_stdout_sha256": row["stdout_sha256"],
        "expected_move_sha256": row["old_motion_sha256"], "T": int(row["T"]),
        "expected_X": int(row["X"]), "expected_steps": int(row["base_steps"]),
        "expected_visits": int(row["X"])-1, "expected_free_T": int(row["free_T_minus_base"]),
    }
    try:
        errs = []
        for role in ("input", "stdout"):
            p = row[f"{role}_member"]
            if p not in members:
                errs.append(f"{role}_{failures.get(p, 'member_missing')}")
                continue
            identity = digest(members[p])
            result[f"observed_{role}_sha256"] = identity
            if result[f"expected_{role}_sha256"] != identity:
                errs.append(f"{role}_sha_mismatch")
        need(not errs, "+".join(errs))
        shortest, steps, arcs, events, keys, n_walls, n_s, success = replay(
            members[row["input_member"]], members[row["stdout_member"]], row
        )
        mh = digest("\n".join(f"{u//int(row['N'])},{u%int(row['N'])},{d}" for u, d in events).encode("ascii"))
        result.update(observed_X=shortest, observed_steps=steps, observed_free_T=int(row["T"])-steps,
                      observed_move_sha256=mh)
        need(success and steps <= int(row["T"]), "not_completed_by_T")
        need(steps == shortest == int(row["base_steps"]) and n_walls == n_s == 0, "old_not_strictly_shortest")
        need(mh == row["old_motion_sha256"], "old_move_sha_mismatch")
        result.update(compute_geometry(arcs, events, keys, int(row["N"]), n_walls, n_s))
        result["status"] = "VERIFIED"
    except AuditError as e:
        result["reason"] = str(e)
    except (ValueError, IndexError, UnicodeError) as e:
        result["reason"] = f"parse_{type(e).__name__}"
    return result


def totals(rows):
    verified = [r for r in rows if r["status"] == "VERIFIED"]
    return {
        "roster": len(rows), "verified": len(verified), "unknown": len(rows)-len(verified),
        "known_visit_denominator_from_signed_roster": sum(r["expected_visits"] for r in rows),
        "unknown_visit_denominator": sum(r["expected_visits"] for r in rows if r["status"] != "VERIFIED"),
        "known_cases_with_candidate": sum(r["eligible_visits"] > 0 for r in verified),
        "known_cases_with_interior_candidate": sum(r["interior_pairs"] > 0 for r in verified),
        "known_cases_with_border_candidate": sum(r["border_pairs"] > 0 for r in verified),
        "verified_slack_min_max": [min(r["observed_free_T"] for r in verified),
                                    max(r["observed_free_T"] for r in verified)] if verified else [],
        "unknown_reasons": dict(Counter(r["reason"] for r in rows if r["status"] != "VERIFIED")),
        "totals_on_verified_only": {k: sum(r[k] for r in verified) for k in COUNT_KEYS},
    }


def main():
    need(len(sys.argv) == 3, "argument_count")
    base, lock_path = map(Path, sys.argv[1:])
    need(base.is_absolute() and lock_path.is_absolute(), "absolute_argument_paths")
    need(os.sched_getaffinity(0) == {8}, "requires_cpu8")
    roster, seal = read_roster()
    fd = nofollow(lock_path)
    st = os.fstat(fd)
    need((st.st_dev, st.st_ino) == LOCK_ID, "shared_lock_identity")
    try:
        fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        os.close(fd)
        print("BUSY: no one-shot start and no archive was opened", flush=True)
        return 75
    acquired = event_now()
    started = False
    try:
        print("LOCK_ACQUIRED", acquired, f"{st.st_dev}:{st.st_ino}", "CPU8", flush=True)
        OUT.mkdir()  # atomic one-shot gate, never re-use a prior checked directory
        started = True
        jsonwrite(OUT/"OPEN.json", {"acquired_utc": acquired, "cpu": 8, "freeze": seal, "shared_lock_id": list(LOCK_ID)})
        results, groups, artifacts = [], {}, {}
        for group in PACKS:
            selected = [r for r in roster if r["cohort"] == group]
            pack, failures, manifest = archive_read(base, group, selected)
            rr = [measure(row, pack, failures) for row in selected]
            results.extend(rr)
            groups[group] = totals(rr)
            artifacts[group] = manifest
        with (OUT/"per_case.csv").open("x", encoding="utf-8", newline="") as fp:
            wr = csv.DictWriter(fp, fieldnames=(*META_FIELDS, *COUNT_KEYS), lineterminator="\n")
            wr.writeheader()
            wr.writerows(results)
        jsonwrite(OUT/"archive_proof.json", artifacts)
        jsonwrite(OUT/"summary.json", {
            "scope": "already_used_probe_dev_saved_parent_replay_and_geometry_only_no_score",
            "cases": totals(results), "groups": groups,
        })
        print("COMPLETE", json.dumps({k: len([r for r in results if r["status"] == k])
                                      for k in ("VERIFIED", "UNKNOWN")}, sort_keys=True), flush=True)
    finally:
        fcntl.flock(fd, fcntl.LOCK_UN)
        released = event_now()
        os.close(fd)
        print("LOCK_RELEASED", released, flush=True)
        if started:
            jsonwrite(OUT/"LOCK_EVENTS.json", {"acquired_utc": acquired, "released_utc": released,
                                                "cpu": 8, "shared_lock_id": list(LOCK_ID)})
    return 0


if __name__ == "__main__":
    sys.exit(main())
