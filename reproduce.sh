#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
ulimit -c 0
export LANES=${LANES:-2}
mode=${1:-records}
case "$mode" in
 records) make bin/geometry/diamond; bash tools/replay.sh; bash tools/ten.sh records ;;
 smoke) make -j"${JOBS:-2}" tests bin/joint; bash tools/smoke.sh ;;
 ten-records) bash tools/ten.sh records ;;
 maps) bash tools/maps.sh ;;
 large) bash tools/large.sh ;;
 oracle) make bin/draw; bash tools/ten.sh oracle ;;
 ten) make -j"${JOBS:-2}" bin/extended bin/joint; bash tools/ten.sh measure ;;
 road) make -j"${JOBS:-2}" bin/joint bin/extended; bash tools/ten.sh test ;;
 support) make -j"${JOBS:-2}"; bash tools/full.sh ;;
 full) make -j"${JOBS:-2}"; bash tools/ten.sh measure; bash tools/full.sh ;;
 resample) make -j"${JOBS:-2}" bin/draw bin/joint; bash tools/resample.sh ;;
 plots) bash tools/plots.sh ;;
 *) echo 'Use records, ten-records, smoke, maps, large, oracle, road, ten, support, resample, full or plots.' >&2;exit 2;;
esac
