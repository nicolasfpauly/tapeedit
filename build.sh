set -e
export PATH="$PWD/hk/tc/bin:$PATH"
K=$PWD/sdk/ext/kennel
python3 "$K/tools/kennel/pack.py" "$K/synth_sdk/plugins/tapeedit" -o "$PWD/outputs/tapeedit.knl" --toolchain "$PWD/hk/tc"
