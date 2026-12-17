set -euo pipefail
taskset -pc 8 $$
python3 cohort.py dev-d2-B 192 --region d2
python3 run.py dev-d2-B d2-B second fold joint ford expanded bank14 tail4 |tee checks/dev-B.log
