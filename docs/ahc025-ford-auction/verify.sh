set -eu
dir=${1:-scratch-build}
mkdir -p "$dir"
for item in base:incumbent oldwork:oldwork extension:extension strong:strong solver:solver;do
  g++ -std=gnu++23 "${item#*:}.cpp" -o "$dir/${item%:*}"
done
for name in tests/{order,replay,tilt}.cpp examples/order.cpp;do
 g++ -std=gnu++23 "$name" -o "$dir/unit"
 "$dir/unit"
done
sha256sum "$dir"/{base,oldwork,extension,strong,solver}
