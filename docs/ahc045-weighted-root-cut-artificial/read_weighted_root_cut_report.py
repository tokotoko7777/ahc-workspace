#!/usr/bin/env python3
import base64,csv,gzip,hashlib,io,json,sys
from pathlib import Path
from collections import Counter
h=lambda s:hashlib.sha256(s).hexdigest()
if len(sys.argv) not in (2,3) or (len(sys.argv)==3 and sys.argv[2]!="--emit-csv"):
 raise SystemExit("usage: read_weighted_root_cut_report.py REPORT.json [--emit-csv]")
raw=Path(sys.argv[1]).read_bytes()
obj=json.loads(raw)
body=gzip.decompress(base64.b64decode(obj["grid_csv_gzip_base64"],validate=True))
rows=list(csv.DictReader(io.StringIO(body.decode())))
assert len(rows)==720
assert sorted(int(r["grid_index"]) for r in rows)==list(range(720))
assert len({r["roles_point_indices"] for r in rows})==720
assert h(body)==obj["grid_csv_plain_sha256"] and len(body)==obj["grid_csv_plain_bytes"]
assert dict(Counter(r["status"] for r in rows))==obj["grid_status"]
assert sum(int(a["gain_weighted"]) for a in rows)==obj["grid_outcome_counts"]["mixed_sum_gain"]
assert sum(int(a["gain_strong_leaf"]) for a in rows)==obj["grid_outcome_counts"]["leaf_sum_gain"]
for row in obj["named"]:
 assert row["old_sha"]==row["shadow_sha"]==row["leaf_same_p_sha"]
 assert (row["weighted_true_gain_applied"]==0)==(row["old_sha"]==row["weighted_sha"])
 assert (row["strong_control_gain_applied"]==0)==(row["old_sha"]==row["strong_control_sha"])
 assert row["weighted_query"]==row["shadow_query"] and row["weighted_reply"]==row["shadow_reply"]
 assert row["weighted_paid_extra"]==row["strong_control_paid"]==1
if len(sys.argv)==3:
 sys.stdout.buffer.write(body)
 raise SystemExit(0)
print(json.dumps({"json_bytes":len(raw),"json_sha256":h(raw),"csv_bytes":len(body),"csv_sha256":h(body),"all_rows":len(rows),"named_signatures_checked":len(obj["named"]),"structured_stdout_only":raw.endswith(b"\n") and raw.count(b"\n")==1},sort_keys=True))
