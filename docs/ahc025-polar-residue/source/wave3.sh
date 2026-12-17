set -euo pipefail
taskset -pc 8 $$
python3 extend_tail.py
for test in optimal polar_tail;do
 g++ -std=gnu++23 tests/$test.cpp -o build/$test
 build/$test|tee checks/$test.txt
done
for i in 3 4 5;do
 g++ -std=gnu++23 -DMODE=3 -DBRANCH=$i study_tail.cpp -o build/tail$i
done
python3 run.py dev-d2-natural d2-dev-03 tail3 tail4 tail5|tee checks/dev-tail.log
