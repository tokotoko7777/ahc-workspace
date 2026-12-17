set -eu
mkdir -p build checks results dev out
g++ -std=gnu++23 tests/sites.cpp -o build/sites
build/sites |tee checks/sites.txt
g++ -std=gnu++23 examples/hinge.cpp -o build/hinge
build/hinge |tee checks/hinge.txt
g++ -std=gnu++23 incumbent.cpp -o build/base
for a in solver oldwork;do
 python3 clean.py --arm "$a" --out "build/$a.cpp"
 cmp "$a.cpp" "build/$a.cpp"
 g++ -std=gnu++23 "$a.cpp" -o "build/$a"
done
