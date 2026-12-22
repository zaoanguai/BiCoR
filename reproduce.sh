#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
ulimit -c 0
export LANES=${LANES:-2}
mode=${1:-records}
case "$mode" in
 records) make bin/geometry/diamond; bash tools/replay.sh ;;
 smoke) make -j"${JOBS:-2}" tests bin/joint; bash tools/smoke.sh ;;
 maps) bash tools/maps.sh ;;
 road) make bin/joint; bash tools/road.sh ;;
 full) make -j"${JOBS:-2}";bash tools/full.sh ;;
 resample) make -j"${JOBS:-2}" bin/draw bin/joint; bash tools/resample.sh ;;
 plots) bash tools/plots.sh ;;
 *) echo 'Use records, smoke, maps, road, resample, full or plots.' >&2;exit 2;;
esac
