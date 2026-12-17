set -euo pipefail
taskset -pc 8 $$
python3 improve.py
for test in optjoint polar_joint;do
 g++ -std=gnu++23 -DFJ_PLAN=2 tests/$test.cpp -o build/$test
 build/$test|tee checks/$test.txt
done
for src in '0 0 joint' '1 0 ford' '2 0 expanded' '2 14 bank14';do
 read -r plan bank name <<< "$src"
 g++ -std=gnu++23 -DFJ_PLAN=$plan -DD2_BANK=$bank -DMODE=3 -DBRANCH=6 study_joint.cpp -o build/$name
done
if [ ! -e build/second ];then ln -s ../../high-transfer/build/solver build/second;fi
sha256sum build/second
python3 run.py dev-d2-natural d2-dev-04 second joint ford expanded bank14|tee checks/dev-joint.log
