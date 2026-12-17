#!/usr/bin/env bash
# Run only with actual parent approval and the common external flock.
set -euo pipefail
[[ "${AHC048_FIXED_STUDY_LOCK:-}" == held ]]
[[ $# -ge 3 ]]
S="$(cd -- "$(dirname -- "$0")" && pwd)"
ROOT="$1"; Q16="$2"; OUT="$3"; shift 3
COMMON=(--root "$ROOT" --q16-stage "$Q16" --dest "$OUT" --approved-fixed-study)
P=(python3 -B "$S/run_q16_fixed.py")
"${P[@]}" freeze "${COMMON[@]}" "$@"
read -r manifest _ < "$OUT/frozen/manifest.sha256"
"${P[@]}" capture "${COMMON[@]}" --manifest-sha "$manifest"
read -r capture _ < "$OUT/incumbent/frozen-capture.sha256"
"${P[@]}" compare "${COMMON[@]}" --manifest-sha "$manifest" --capture-sha "$capture"
"${P[@]}" readback --dest "$OUT" --manifest-sha "$manifest" --capture-sha "$capture"
