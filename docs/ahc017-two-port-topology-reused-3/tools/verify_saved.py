"""Verify/import only this result's frozen text tables; never open old inputs or schedules."""
from pathlib import Path
from hashlib import sha256
from fractions import Fraction
import csv
import importlib.util
import json
import sys

ROOT=Path(__file__).resolve().parent.parent
FROZEN=ROOT/"frozen"
E=ROOT/"evidence"

def verify():
    spec=importlib.util.spec_from_file_location("topology_saved_readback",FROZEN/"src/readback.py")
    rd=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(rd)
    sealed=json.loads((FROZEN/"protocol/SEAL.json").read_text())
    readback=json.loads((E/"READBACK.json").read_text())
    # Normalize the Python tuples in ordered_slots to their serialized arrays.
    if json.loads(json.dumps(rd.verify(E,sealed)))!=readback:
        raise ValueError("saved readback changed")
    dec=json.loads((E/"DECISION.json").read_text())
    body=json.loads((E/"PRIMARY.json").read_text())
    begin,end=(E/"lock.log").read_text().splitlines()
    started=begin.split()[0].split("=")[1]
    unlocked=end.split()[0].split("=")[1]
    if not ((ROOT/"results/before-payload.utc").read_text().strip()<started<=unlocked
            and end.endswith("exit=0 unlock=0")):
        raise ValueError("lock/pre-payload chronology")
    hits=[]
    for row in body:
        t=row["topology"]
        if not (0<=4*t["X"]<=t["S"]):
            raise ValueError("pre-payload analytical box bound violated")
        hits.append([row["case"],row["day"]])
    captures=json.loads((E/"PAYLOAD_RECEIPT.json").read_text())
    records={(r["case"],r["kind"]):r for r in captures["files"]}
    if len(records)!=6 or not captures["all_payloads_match"]:
        raise ValueError("payload receipt failed")
    for r in sealed["selected"]:
        for label in ("input","schedule"):
            c=records[r["file"],label]
            expected=r[f"previous_{label}_sha256"]
            if not c["actual_sha256"]==c["previous_sha256"]==expected or c["status"]!="OK":
                raise ValueError("payload identities differ")
    if dec["status"]!="FAIL_CORE_SHRINK" or dec["pass_gate"] or len(hits)!=12:
        raise ValueError("recorded shape decision differs")
    q=dec["closed_totals"]
    return dict(status="VERIFIED_STORED_RESULT", readiness_manifest_sha256=sha256((FROZEN/"SHA256SUMS").read_bytes()).hexdigest(),
                payload_receipts_matched=6,paired_readback=readback["paired_successes"],
                fixed_case_days=hits,box_bound_4x_le_s=12,
                raw_result_readback_sha256=sha256((E/"READBACK.json").read_bytes()).hexdigest(),
                gate=dec["status"],closed_savings_fraction=str(Fraction(q["S"],q["R"])),
                closed_savings_pct=f'{100*q["S"]/q["R"]:.6f}', condition_10pct_days=dec["ten_pct_days"],
                lock_acquired_utc=started,lock_released_utc=unlocked,claims_rank_or_speed=False)
if __name__=="__main__":
    json.dump(verify(),sys.stdout,ensure_ascii=True,indent=2,sort_keys=True)
    print()
