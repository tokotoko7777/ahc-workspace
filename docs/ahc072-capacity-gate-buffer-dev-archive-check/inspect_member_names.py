#!/usr/bin/env python3
"""Compare tar headers against a fixed ten-case ledger. Does not extract member bytes."""
import argparse, base64, collections, csv, hashlib, io, json
from pathlib import Path, PurePosixPath
import sys, tarfile

p = argparse.ArgumentParser()
p.add_argument("archive")
p.add_argument("--expected-sha256")
p.add_argument("--expected-bytes", type=int)
p.add_argument("--list-reference-members", action="store_true")
p.add_argument("--archive-label", required=True)
p.add_argument("--with-names-for-only-relevant-suffixes", action="store_true")
args = p.parse_args()
if args.archive == "-":
    b = base64.b64decode(sys.stdin.buffer.read().strip(), validate=True)
else:
    b = Path(args.archive).read_bytes()
sha = hashlib.sha256(b).hexdigest()
if args.expected_sha256 is not None and args.expected_sha256 != sha:
    raise ValueError("archive digest does not match source manifest")
if args.expected_bytes is not None and len(b) != args.expected_bytes:
    raise ValueError("archive byte count does not match source metadata")
refs = list(csv.DictReader(Path(__file__).with_name("DEV_REFERENCE_META.tsv").open(), delimiter="\t"))
if len(refs) != 10 or collections.Counter(v["dev_stratum"] for v in refs) != {"ordinary": 6, "long": 4}:
    raise ValueError("the fixed tuned development denominator changed")
names = {}
counts = collections.Counter()
with tarfile.open(fileobj=io.BytesIO(b), mode="r:gz") as ar:
    # Scan tar headers only, do not call extractfile/extract/extractall.
    for item in ar:
        q = PurePosixPath(item.name)
        if q.is_absolute() or ".." in q.parts:
            raise ValueError("unsafe tar header")
        q = str(q)
        if q == "." and item.isdir():
            continue
        if q in names:
            raise ValueError("duplicate normalized tar path " + q)
        names[q] = item
        counts["regular" if item.isfile() else "dir" if item.isdir() else "other"] += 1
meta = []
kinds = ("original_input", "old_stdout")
for row in refs:
    item = {"stratum": row["dev_stratum"], "dev_file": row["dev_file"], "seed": row["seed"]}
    for k in kinds:
        expect = row[k + "_path_from_producer"]
        subpath = expect.removeprefix("run/")
        # Archives may have an entry root prepended or omit the run/ wrapper. Match
        # the complete role-specific suffix, never any bare ordinal such as 0000.txt.
        hit = [n for n in names if n == subpath or n.endswith("/" + subpath)]
        if len(hit) > 1 or any(not names[d].isfile() for d in hit):
            raise ValueError(f"ambiguous or nonregular original role: {k}, {hit}")
        item[k] = {"expected_suffix": subpath,
                   "tar_header_matches": [[d, names[d].size] for d in hit]}
    if args.with_names_for_only_relevant_suffixes:
        rest = [n for n in names if names[n].isfile() and n.split("/")[-1] == row["dev_file"] + ".txt"]
        item["non_role_matching_basenames_not_counted"] = sorted(rest)
    meta.append(item)
out = {"archive_label": args.archive_label, "contents_read": False, "archive_sha256": sha,
       "expected_sha256_available": args.expected_sha256 is not None,
       "archive_bytes": len(b), "tar_header_counts": dict(counts),
       "roles": {k: sum(bool(a[k]["tar_header_matches"]) for a in meta) for k in kinds},
       "both": sum(all(a[k]["tar_header_matches"] for k in kinds) for a in meta),
       "denominator": len(meta), "members": meta}
if args.list_reference_members:
    t = ("reference/", "fresh/")
    out["all_regular_names_in_relevant_role_dirs"] = sorted(n for n in names if names[n].isfile()
                                                            and any(n.startswith(x) or "/" + x in n for x in t))
print(json.dumps(out, ensure_ascii=False, sort_keys=True, indent=2))
