#!/usr/bin/env python3
"""Expand counts only; exact runner and bootstrap logic otherwise unchanged."""
from pathlib import Path
import hashlib,sys
a,output=map(Path,sys.argv[1:])
s=a.read_text()
changes=[
 ('One-shot independent small pilot. Do not promote to a genuine evaluation.',
  'One-shot preregistered wide gate. Never execute a genuine evaluation.'),
 ('assert len(data)==24','assert len(data)==96'),
 ('assert len(tab)==36','assert len(tab)==144'),
 ('assert len(all_live)==32 and len(fixed)==16 and len(clocked)==12','assert len(all_live)==192 and len(fixed)==96 and len(clocked)==12'),
 ('if len(diffs)!=8:return result','if len(diffs)!=48:return result'),
 ('assert len(gr)==4 and all(len(r)==2 for r in gr.values())','assert len(gr)==4 and all(len(r)==12 for r in gr.values())'),
 ('assert len(by)==12','assert len(by)==48'),
 ('ready=len(rlog)==12','ready=len(rlog)==48'),
 ("len({r['sha256'] for r in rows})==20","len({r['sha256'] for r in rows})==96"),
 ('assert len(pos)==12 and len(neg)==8','assert len(pos)==48 and len(neg)==48'),
 ('small_pass=x[\'pass_gate\'] and y[\'pass_gate\']','wide_gate_pass=x[\'pass_gate\'] and y[\'pass_gate\']'),
 ('not_final_gate=True','formal_needs_parent_audit=True'),
]
for a,b in changes:
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
output.write_text(s)
