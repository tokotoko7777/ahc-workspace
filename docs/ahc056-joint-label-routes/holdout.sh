#!/usr/bin/env bash
set -euo pipefail
vis=$(realpath "${1:?official vis}");gen=$(realpath "${2:?official gen}");seeds=$(realpath "${3:?official seed IDs}")
pick=${4:?frozen arm};cpu=${5:-3}
case "$pick" in
 varCap) pair=varJointCap;;
 chooseCap) pair=chooseJoint;;
 refreshCap) pair=refreshJoint;;
 varJointCap) pair=varCap;;
 chooseJoint|chooseIndep|chooseSolo|choosePressure) pair=chooseCap;;
 refreshJoint) pair=refreshCap;;
 *) exit 1;;
esac
[ -f publication/FROZEN.txt ]
grep -q "^candidate=$pick$" publication/FROZEN.txt
(cd build;sha256sum -c ../publication/frozen-sources.sha256)
for group in rep rep-stress; do
 if [ ! -f "dev/$group/manifest.csv" ]; then python3 -B publication/cases.py "$gen" "$seeds" dev "$group";fi
 python3 -B publication/run.py "$vis" "dev/$group" "results/held-$group" \
 base=build/base more=build/more more255=build/more255 "$pick=build/$pick" "$pair=build/$pair" --cpu "$cpu" --resume
done
python3 -B publication/gate.py results/held-rep/scores.csv results/held-rep-stress/scores.csv --holdout --candidate "$pick"
