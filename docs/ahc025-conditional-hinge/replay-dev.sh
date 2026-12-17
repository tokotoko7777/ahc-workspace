# Run in a fresh local copy. "tools" must point to the extracted official Rust tools.
set -eu
cpu=${1:-8}
bash verify.sh
python3 cohort.py probe 128
python3 cohort.py naturalA 108 --region lowmid
python3 cohort.py naturalB 156 --region lowmid
python3 cohort.py targetA 84 --region many
python3 cohort.py targetB 84 --region small
python3 panel.py dev-edge
python3 run.py probe probe base --cpu "$cpu"
python3 diagnose.py probe probe >results/probe-post.txt
sed 's/,stop,75000);/,stop,150000);/' incumbent.cpp > build/long.cpp
g++ -std=gnu++23 build/long.cpp -o build/long
python3 make_ep.py --output build/ep.cpp
g++ -std=gnu++23 build/ep.cpp -o build/ep
for v in arms0 ep18 ep05 adf05 adf18 epLate old150 old110 old220 old340;do ln -s ep "build/$v";done
python3 make.py --output build/wd.cpp
g++ -std=gnu++23 build/wd.cpp -o build/wd
for v in pure cap capPure tilt tiltPure capep tiltep epPure; do ln -s wd "build/$v";done
for a in raw shadow short;do python3 clean.py --arm "$a";g++ -std=gnu++23 "$a.cpp" -o "build/$a";done
run(){ python3 run.py "$@" --cpu "$cpu"; }
run naturalA naturalA-old base long
run naturalA naturalA-ep arms0 ep18 adf05 ep05 adf18
run naturalA naturalA-window pure cap capPure tilt tiltPure
run naturalA naturalA-strong old220 capep tiltep
run naturalB naturalB base old220 pure cap tilt capPure
run targetA targetA base old220 pure cap tilt
run targetB targetB base old220 pure cap tilt
run naturalA naturalA-c solver raw oldwork shadow short
run naturalB naturalB-c solver oldwork shadow short capep tiltep
run targetA targetA-c solver oldwork
run targetB targetB-c solver oldwork
run dev-edge dev-edge base oldwork solver
python3 auditdev.py >checks/full-dev.txt
python3 freeze.py solver oldwork
