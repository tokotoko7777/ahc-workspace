set -euo pipefail
dir="${1:-scratch-build}"
mkdir -p "$dir"
g++ -std=gnu++23 incumbent.cpp -o "$dir/base"
g++ -std=gnu++23 -DD2_DIRECT_MID=2 direct.cpp -o "$dir/mid2"
g++ -std=gnu++23 solver.cpp -o "$dir/solver"
g++ -std=gnu++23 matched.cpp -o "$dir/matched"
for f in tests/{optjoint,polar_joint}.cpp examples/partition.cpp;do
 g++ -std=gnu++23 -DFJ_PLAN=2 "$f" -o "$dir/test"
 "$dir/test"
done
sha256sum "$dir"/{base,mid2,matched,solver}
