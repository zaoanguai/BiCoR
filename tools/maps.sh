#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "$(dirname "$0")/..")
archive=${MAPS_ZIP:-"$base/work/Maps.zip"}
if [ ! -s "$archive" ];then
 if [ -n "${MAPS_ZIP:-}" ];then echo "Missing MAPS_ZIP: $archive" >&2;exit 1;fi
 mkdir -p "$base/work"
 echo 'Downloading BOAstar Maps.zip from the upstream Google Drive link.'
 url='https://drive.usercontent.google.com/download?id=1n95JsiNVCwHpQvu9kWLAlPyOUFkw9_jP&export=download&confirm=t'
 tmp=$(mktemp "$base/work/download.XXXXXXXX")
 curl --proto '=https' --proto-redir '=https' -fLsS --retry 2 "$url" -o "$tmp"
 if ! unzip -tqq "$tmp";then
  echo 'Google Drive did not serve a ZIP. See README for the manual option.' >&2
  exit 1
 fi
 mv "$tmp" "$archive"
fi
archive=$(realpath "$archive")
echo "Using $archive"
mkdir -p "$base/work"
cd "$base/work"
mkdir -p data
unzip -qjo "$archive" Maps/{NY,BAY,COL,FLA,NW,NE,CAL,LKS}-road-d.txt -d data
sha256sum -c "$base/inputs/maps.sha256"
