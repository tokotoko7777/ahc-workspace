#!/usr/bin/env python3
"""Derive the new guard-only harness, not a new solver/evaluation implementation."""
import hashlib
from pathlib import Path
a=Path('stage/run_k4_dual_v2.py').read_bytes()
assert hashlib.sha256(a).hexdigest()=='db9303125f8ff1d7d1fa74f9dd0883000fd76d295b25c35119be6c5678d74790'
x=a.decode()
for old,new in (
    ('assert len(dirs)==7','assert len(dirs)==4'),
    ('==[24,8,8,4,4,4,4]','==[12,12,12,12]'),
    ("for t in ('positive','negative','fixed'):", "for t in ('negative','fixed'):"),
    ("if i>=len(group) or ((t=='positive')!=(g<3)):continue","if i>=len(group):continue"),
    ("order=negative_orders[i];work=0","order=negative_orders[i%4];work=0"),
    ('assert len(table)==40*3+16*4+16*2','assert len(table)==48*4+48*2')):
    assert x.count(old)==1
    x=x.replace(old,new)
Path('stage/run_k4_guard_v3.py').write_text(x)
