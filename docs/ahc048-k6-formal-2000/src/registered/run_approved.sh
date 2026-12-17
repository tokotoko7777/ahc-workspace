#!/usr/bin/env bash
# Parent approval is required in addition to this manual arming token.
set -euo pipefail
[[ ${1:-unset} == approved-after-k6-wide-parent && $# == 1 ]] || { echo 'not armed'; exit 2; }
cd "$(dirname "$0")/.."; home="$PWD"; root="$(dirname "$home")"
run="$home/run"; wide="$root/ahc048_k6_wide_gate_20261217/run/measured/summary.json"
reference="$root/ahc048_dose_residue_balance_20261217/run"
lock=/workspace/shared/ahc-matched-benchmark.lock
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1
[[ ! -e "$run/approval.lock.log" && ! -e "$run/verified" && ! -e "$run/solo-gen" && ! -e "$run/solo-run" && ! -e "$run/formal-2000" ]]
sha256sum --strict -c REGISTERED_SHA256SUMS
[[ $(sha256sum "$wide" | cut -d' ' -f1) == 7b3f9eb4f40e24126adb1a7137200684be959c1aa42261a7f92937a12eeafa1a ]]
python3 -B -c 'import json,sys;z=json.load(open(sys.argv[1]));assert z["passed"] is True' "$wide"
exec 9>"$lock"; flock -x -n 9 || { echo 'shared timing lock occupied; did not start'; exit 75; }
export K6_FORMAL_APPROVAL=approved K6_FORMAL_LOCK=held
log="$run/approval.lock.log"; (set -o noclobber; echo "acquired_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" >"$log")
trap 'result=$?; flock -u 9; echo "released_jst=$(TZ=Asia/Tokyo date --iso-8601=ns) exit=$result" | tee -a "$log"; exit "$result"' EXIT
echo "parent_approved=K6_wide; solo=core6; formal=core0-6" | tee -a "$log"
python3 -B -c 'import json,os,platform,time; d={"affinity": sorted(os.sched_getaffinity(0)), "machine":platform.machine(),"monotonic":vars(time.get_clock_info("monotonic"))}; print("cpu_setup:",json.dumps(d,sort_keys=True))' | tee -a "$log"
python3 -B tools/audit_formal.py preflight "$reference/render-formal" "$reference/k5-formal-2000" "$run/verified"
python3 -B tools/generate_solo9.py "$run/preregistered" "$run/solo-gen"
echo "solo_start_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" | tee -a "$log"
python3 -B tools/run_formal.py solo "$run/solo-gen/solo.csv" "$run/solo-run"
echo "batch_start_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" | tee -a "$log"
python3 -B tools/run_formal.py batch "$run/verified/formal.csv" "$run/formal-2000" --verified-solo "$run/solo-run/solo.json"
echo "batch_completed_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" | tee -a "$log"
python3 -B tools/audit_formal.py audit "$reference/render-formal" "$reference/k5-formal-2000" "$run/verified" --batch "$run/formal-2000"
echo "audit_completed_jst=$(TZ=Asia/Tokyo date --iso-8601=ns)" | tee -a "$log"
