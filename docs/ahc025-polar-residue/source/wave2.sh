set -euo pipefail
taskset -pc 8 $$
python3 idea2.py
g++ -std=gnu++23 tests/polar_fold.cpp -o build/testfold
build/testfold|tee checks/synthetic-fold.txt
g++ -std=gnu++23 -DMODE=3 -DBRANCH=1 study_fold.cpp -o build/fold
g++ -std=gnu++23 -DMODE=3 -DBRANCH=0 study_fold.cpp -o build/foldonce
python3 run.py dev-d2-natural d2-dev-02 fold foldonce|tee checks/dev-fold.log
