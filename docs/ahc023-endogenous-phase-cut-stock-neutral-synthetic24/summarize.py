"""Read back only the frozen synthetic CSV/TSV records; does not run a solver."""
from collections import Counter, defaultdict
import csv
import itertools
import json
from pathlib import Path

def check(ok, reason):
    if not ok:
        raise ValueError(reason)

def records(p):
    return [line for line in csv.reader(p.open(), delimiter="\t") if line]

def seq(l, n):
    return [next(l) for _ in range(n)]

def quantities(l, n):
    return tuple(map(int, seq(l, n)))

def groups(p):
    x = defaultdict(list)
    for k, *v in records(p):
        x[k].append(v)
    return x

tokens = iter(Path("fixtures24.txt").read_text().split())
check(next(tokens) == "AHC023_PHASE_CUT_TOYS_V1", "fixture version")
books = {}
for _ in range(int(next(tokens))):
    check(next(tokens) == "CASE", "missing fixture")
    n = next(tokens)
    N, T, root = quantities(tokens, 3)
    check(next(tokens) == "EDGES", "fixture edges")
    edges = [quantities(tokens, 2) for _ in range(int(next(tokens)))]
    check(next(tokens) == "TYPES", "fixture types")
    types = [quantities(tokens, 3) for _ in range(int(next(tokens)))]
    check(next(tokens) == "SCOPE", "fixture scope")
    scope = next(tokens)
    check(next(tokens) == "PARENT", "fixture pins")
    pins = [seq(tokens, 4) for _ in range(int(next(tokens)))]
    check(next(tokens) == "END", "fixture footer")
    adj = [[] for _ in range(N)]
    for u, v in edges:
        adj[u].append(v)
        adj[v].append(u)
    id_type = [k for k, (_, _, c) in enumerate(types) for _ in range(c)]
    fixed = {int(i): (int(v), int(p)) for i, v, p, f in pins if f == "A"}
    check(len(fixed) == len(pins), "fixed plan contains non-A pin")
    mutable = [v for v, f in enumerate(scope) if f == "1"]
    left = Counter(id_type)
    left.subtract(id_type[i] for i in fixed)
    check(all(c == 0 or c >= len(mutable) for c in left.values()), "not truly stock neutral")
    book = dict(N=N, T=T, adj=adj, root=root, types=types, id_type=id_type, fixed=fixed,
                scope=scope, mutable=mutable, left=left)
    books[n] = book
check(next(tokens, None) is None and len(books) == 24, "not all fixtures consumed")

def reach(adj, root, blocked):
    if root in blocked:
        return set()
    q = [root]
    seen = {root}
    for u in q:
        for v in adj[u]:
            if v not in blocked and v not in seen:
                seen.add(v)
                q.append(v)
    return seen

def shape(b, text):
    p = {}
    busy = set()
    crops = []
    for cell in text.strip(";").split(";"):
        i, v, P = map(int, cell.split(":"))
        check(0 <= i < len(b["id_type"]) and i not in p, "invalid or repeated ID")
        p[i] = (v, P)
        k = b["id_type"][i]
        S, D, _ = b["types"][k]
        check(0 <= v < b["N"] and 1 <= P <= S, "invalid location or start")
        check(b["scope"][v] == "1" or b["fixed"].get(i) == (v, P), "outside proposed scope")
        for t in range(P, D+1):
            check((v, t) not in busy, "closed period overlap")
            busy.add((v, t))
        crops.append((v, P, D, D-S+1, k))
    check(all(p.get(i) == pos for i, pos in b["fixed"].items()), "lost immovable job")
    caps = Counter(k for _, _, _, _, k in crops)
    check(all(v <= b["types"][k][2] for k, v in caps.items()), "stock overflow")
    return crops

def phase(b, crops, focus):
    # Explicitly treat planting and harvest separately, not by shared optimizer state.
    missed, focus_missed = 0, 0
    for t in range(1, b["T"]+1):
        busy = {v for v, p, d, _, _ in crops if p < t <= d}
        seen = reach(b["adj"], b["root"], busy)
        for v, p, _, _, _ in crops:
            if p == t and v not in seen:
                missed += 1
                focus_missed += t-1 == focus and v in {2,8}
        busy = {v for v, p, d, _, _ in crops if p <= t < d}
        seen = reach(b["adj"], b["root"], busy)
        for v, _, d, _, _ in crops:
            if d == t and v not in seen:
                missed += 1
                focus_missed += t == focus and v in {2,8}
    return missed, focus_missed

def structural_counts(b):
    static = {v for v, _ in b["fixed"].values()}
    use = sorted(static | set(b["mutable"]))
    gap, dp, tape, ct, members = 0, 0, [], 0, 0
    pins = shape(b, ";".join(f"{i}:{v}:{p}" for i, (v,p) in b["fixed"].items()))
    for v in b["mutable"]:
        blocked = set(m for u, p, d, _, _ in pins if u == v for m in range(p,d+1))
        for k, (S,D,_) in enumerate(b["types"]):
            if b["left"][k]:
                for P in range(1,S+1):
                    if not any(m in blocked for m in range(P,D+1)):
                        tape.append((v,k,P))
        for L in range(1,b["T"]+1):
            if L in blocked or (L>1 and L-1 not in blocked):
                continue
            R=L
            while R+1<=b["T"] and R+1 not in blocked:
                R+=1
            gap += 1
            dp += sum(b["left"][k]>0 and L<=S and D<=R for k,(S,D,_) in enumerate(b["types"]))
    for l in range(1,len(use)+1):
        for C in itertools.combinations(use,l):
            seen = reach(b["adj"], b["root"], set(C))
            bad = sum(v not in C and v not in seen for v in use)
            ct += 2*(b["T"]+1)*bad
            members += 2*(b["T"]+1)*bad*l
    h=14695981039346656037
    for job in tape:
        for i in job:
            h=(h^i)*1099511628211 % (1<<64)
    return len(tape), f"{h:x}", len(b["mutable"])*(b["T"]//2)+1, ct, gap, dp, members

t = groups(Path("raw-v1/truth.tsv"))
check(set(t) == {"truth", "truth_end"} and t["truth_end"] == [["24", "1"]], "truth receipt")
truth = {}
for f in t["truth"]:
    (name, kind, phase_t, width, bypass, manual, exact, checked, legal, cut_forced, legal_forced,
     tape, tape_sha, passes, cut_keys, okay, ans) = f
    check(manual == exact and okay == "1", "independent truth disagrees")
    b = books[name]
    nc, h, cap, keys, gaps, dp, members = structural_counts(b)
    check((nc,h,cap,keys) == (int(tape),tape_sha,int(passes),int(cut_keys)), "fixed catalog mismatch")
    jobs = shape(b,ans)
    check(phase(b,jobs,int(phase_t)) == (0,0) and sum(f[3] for f in jobs) == int(exact), "bad oracle witness")
    truth[name] = dict(kind=kind, phase=int(phase_t), width=int(width), bypass=int(bypass),
                       exact=int(exact), states=int(checked), legal=int(legal),
                       forced_closed=int(cut_forced), forced_legal=int(legal_forced),
                       candidate_count=nc, tape=h, passes=cap, cut_keys=keys, gaps=gaps, dp=dp, cut_members=members)

raw = groups(Path("raw-v1/comparison.tsv"))
check({k:len(v) for k,v in raw.items()} == {"sweep":576,"twin":192,"case":24,"summary":1}, "all rows expected")
sw = {}
for z in raw["sweep"]:
    name, it, arm, *f = z
    it = int(it)
    keys = ("raw raw_missed focus_missed repaired filled drop insert valid post_fail fill_unfinished "
            "lambda_start lambda_end lambda_focus repair_real fill_real price_rows gaps dp raw_scan "
            "repair_pass repair_slot fill_pass fill_slot validations inventory scan").split()
    check(len(f) == len(keys)+3, "sweep columns")
    s = dict(zip(keys,map(int,f[:-3])))
    s.update(dict(zip(("raw_plan","repair_plan","finish_plan"),f[-3:])))
    check((s["valid"],s["post_fail"],s["fill_unfinished"]) == (1,0,0), "failed candidate")
    a = truth[name]
    check(s["price_rows"] == len(books[name]["types"])+a["cut_members"]+2*a["cut_keys"], "price operations")
    check(s["gaps"] == a["gaps"] and s["dp"] == a["dp"], "different DP work")
    check(s["raw_scan"] == 2 and s["repair_pass"] == s["fill_pass"] == a["passes"], "probe passes")
    check(s["repair_slot"] == s["fill_slot"] == a["passes"]*a["candidate_count"], "tape slots")
    check(s["inventory"] == 3+s["repair_slot"]+s["fill_slot"], "missing stock checks")
    check(s["scan"] == 2+a["passes"]+s["repair_slot"]+s["fill_slot"], "scan count")
    check(s["validations"] == 2, "missing independent final stage")
    for which in ("raw","repair","finish"):
        q = shape(books[name],s[f"{which}_plan"])
        label = {"raw":"raw","repair":"repaired","finish":"filled"}[which]
        check(sum(y[3] for y in q) == s[label], "recorded score doesn't match serialized plan")
        want = (s["raw_missed"],s["focus_missed"]) if which=="raw" else (0,0)
        check(phase(books[name],q,a["phase"]) == want, "recorded phase mismatch")
    check(s["repaired"] <= s["filled"] <= a["exact"], "incorrect legal objective")
    check((name,it,arm) not in sw, "duplicate case arm sweep")
    sw[name,it,arm]=s

effect = focus_drop = same = 0
shadow_cases=set()
raw_focus_changes=[]
for name,it,s,j,k,focus_j,focus_k,hi,same_bit in raw["twin"]:
    i = int(it)
    check(same_bit == "1", "S versus disabled shadow mismatch")
    rs,rj,rk = (sw[name,i,arm] for arm in ("S","J","L0"))
    check(tuple(map(int,(s,j,k,focus_j,focus_k))) ==
          (rs["filled"],rj["filled"],rk["filled"],rj["focus_missed"],rk["focus_missed"]),
          "shadow row disagrees")
    check(all(rs[f] == rk[f] for f in ("raw_plan","repair_plan","finish_plan")), "shadow serialized mismatch")
    is_ = not truth[name]["bypass"] and rj["filled"] > rk["filled"] and rj["focus_missed"] < rk["focus_missed"]
    check(is_ == bool(int(hi)), "shadow effect label")
    if is_:
        shadow_cases.add(name)
    effect += is_
    smaller = not truth[name]["bypass"] and rj["focus_missed"] < rk["focus_missed"]
    if smaller:
        raw_focus_changes.append([name, i, rk["focus_missed"], rj["focus_missed"], rk["filled"], rj["filled"]])
    focus_drop += smaller
    same += 1

cdata = {}
bucket = defaultdict(lambda: dict(n=0,S=0,J=0,gain=0,win=0,tie=0,loss=0,s_truth=0))
for z in raw["case"]:
    name, k, t_, w, b_, baseline, opt, S, J, L0, diff, partial, p0, p1, p2 = z
    a = truth[name]
    base, S, J, L0 = map(int,(baseline,S,J,L0))
    for label, written, p in [("S",S,p0),("J",J,p1),("L0",L0,p2)]:
        scores = [sw[name,i,label]["filled"] for i in range(8)]
        check(max([base]+scores) == written, "recorded best not recomputable")
        check(phase(books[name],shape(books[name],p),a["phase"]) == (0,0), "unsafe case output")
    check((a["kind"],a["phase"],a["width"],a["bypass"],a["exact"],0) ==
          (k,int(t_),int(w),int(b_),int(opt),int(partial)), "case identity or partial failures")
    check(S == L0 and p0 == p2 and J-S == int(diff), "case arms failed paired control")
    label=("open" if a["bypass"] else "closed")+"_"+k+str(a["width"])
    d=bucket[label]; d["n"]+=1;d["S"]+=S;d["J"]+=J;d["gain"]+=J-S;d["s_truth"]+=S==a["exact"]
    d["win" if J>S else "tie" if J==S else "loss"]+=1
    cdata[name]=dict(parent=base,S=S,J=J,L0=L0,exact=a["exact"],delta=J-S,
                     plan_S=p0,plan_J=p1,kind=k,width=int(w),bypass=int(b_),
                     repaired_S=max(sw[name,i,"S"]["repaired"] for i in range(8)),
                     repaired_J=max(sw[name,i,"J"]["repaired"] for i in range(8)))
closed={k:v for k,v in cdata.items() if not v["bypass"]}
g1=sum(x["delta"]>0 and x["kind"]=="G" and x["width"]==1 for x in closed.values())
g2=sum(x["delta"]>0 and x["kind"]=="G" and x["width"]==2 for x in closed.values())
m=sum(x["delta"]>0 and x["kind"]=="M" for x in closed.values())
d_close=sum(x["delta"] for x in closed.values())
d_open=sum(x["delta"] for x in cdata.values() if x["bypass"])
best_gain=max([0]+[x["delta"] for x in closed.values()])
gate=(bool((g1+g2 and m) or (g1 and g2)) and d_close-best_gain>0 and d_open>=0 and effect>0)
summary = dict(zip(raw["summary"][0][::2],map(int,raw["summary"][0][1::2])))
expected=dict(G1_wins=g1,G2_wins=g2,M_wins=m,closed_sum=d_close,max_closed_gain=best_gain,
              closed_excluded=d_close-best_gain,open_sum=d_open,logical_equal=192,shadow_same=same,
              shadow_rescue_effect=effect,
              strong_S_truth=sum(x["S"]==x["exact"] for x in cdata.values()),
              S_J_identical_plan=sum(x["plan_S"]==x["plan_J"] for x in cdata.values()),
              inventory_checks=sum(x["inventory"] for x in sw.values()),phase_scans=sum(x["scan"] for x in sw.values()),
              case_integrity=24,errors=0,integrity=1,gate=int(gate))
check(expected==summary,"final gate disagrees")
print(json.dumps(dict(summary=summary, by_geometry=bucket, cases=cdata,
                      truth_states=sum(x["states"] for x in truth.values()),
                      truth_legal=sum(x["legal"] for x in truth.values()),
                      shadow_raw_focus_reductions=focus_drop, shadow_positive_cases=sorted(shadow_cases),
                      raw_focus_reductions=raw_focus_changes),ensure_ascii=False,indent=2))

