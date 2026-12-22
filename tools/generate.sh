set -euo pipefail
(cd geometry;python3 "$base/experiments/geometry/design.py" generate;sha256sum --quiet -c "$base/inputs/generated.sha256")
for f in geometry/cases/Route*;do ln -s "$PWD/$f" cases/;done
for f in geometry/data/Route*;do ln -s "$PWD/$f" data/;done
