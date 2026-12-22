set -euo pipefail
mkdir -p main/{raw,logs,tables,fixed,aux/{raw,logs,micro,free}} geometry/{logs,tables,raw,audit} tables
mkdir -p data; for f in "$base"/work/data/*-road-d.txt;do ln -s "$f" data/;done
tar xzf "$base/inputs/roads.tar.gz"
tar xzf "$base/inputs/repeated.tar.gz"
sha256sum --quiet -c "$base/inputs/"{cases,maps,repeated}.sha256
for d in main main/aux;do ln -s "$PWD/cases" "$PWD/data" "$d/"; done
ln -s "$base"/bin/{joint,solver,probe} main/
mkdir -p geometry/{data,cases};ln -s "$base"/bin/{joint,geometry/inspect} geometry/
