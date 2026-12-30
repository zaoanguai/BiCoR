set -euo pipefail
g=$1
case "$g" in
 USA) t=70cdf42934bd9e9277ae8ecc08ef8d4561e0441adfd8d4f46159e62e7eaed186;dt=f8636ad1a6b636323ca2fc16ec8fb68144cd4e8bc7f662fbe3d3d9ba9db8b888;;
 CTR) t=8c2aa5aa78aa8a103cc55e9495e64b2fefcbf3e261809714c9c8573edaa95f65;dt=837ddc90f5ac44086cf7c4bf61212be6375b8724d357f703f9a26e41b8b35652;;
 *) exit 2;;
esac
# Reference fingerprints from Zenodo 24461185, scripts/prepare_data.sh.
# The normalized file encodes "p sp n m" followed by "a u v distance time".
gzip -dc "inputs/USA-road-t.$g.gr.gz" | sha256sum |tee "logs/$g.time" |grep "^$t "
LC_ALL=C sed '1s/^/p sp /;2,$s/^/a /' "data/$g-road-d.txt" | sha256sum |tee "logs/$g.dt" |grep "^$dt "
