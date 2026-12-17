#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p checkpoints logs raw results
test ! -f checkpoints/frozen.sha256
sha256sum GATE.md run_holdout.sh src/{incumbent,old_audit,fast,speed,full,nominee,match}.cpp tests/{gate.py,summary.py,run_matched.py,validate_reuse.py,independent.py,verify_path_certificate.py,case_identity.py,audit_authentic.py,solver_time.cpp,make_shadow.py} dev/{spec.json,generate.py} history/excluded-used-seeds.txt bin/{old_audit,fast,speed,full,nominee,match,submit,solver_time} official/{gen,tester,seeds.txt} > checkpoints/frozen.sha256
sha256sum -c checkpoints/frozen.sha256 > checkpoints/frozen.readback
date -Ins > checkpoints/frozen-time.txt
python3 dev/generate.py hold_natural hold_sparse hold_low hold_middle hold_dense hold_long >logs/holdout-generation.log
sha256sum dev/hold_*/{manifest.json,meta.csv,seeds.txt} >checkpoints/holdout.sha256
sha256sum -c checkpoints/holdout.sha256 >>checkpoints/frozen.readback
date -Ins >checkpoints/generated-time.txt
