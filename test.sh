set -e
clang -Itests/host -IS/plugins/tapeedit -O1 -g -fsanitize=address,undefined -Wl,-dead_strip src/direct_browser_test.c S/kennel/kn_fat.c -o tester
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 ./tester
clang -IS/plugins/tapeedit -O1 -g -fsanitize=address,undefined src/disk_test.c S/kennel/kn_fat.c -o disk_test
D=$(mktemp -d)
cp fixtures.py disk_test "$D/"
(cd "$D" && python3 fixtures.py && UBSAN_OPTIONS=halt_on_error=1 ./disk_test && python3 - <<'PY'
from pathlib import Path
assert Path('library/Pad.raw').read_bytes()==bytes.fromhex('00c0')*4410
assert Path('library/Drums/Tonic/tonic-kick-1.raw').read_bytes()==bytes.fromhex('e803')*4096
print('PASS: PCM bytes, 24-bit 48 kHz to 44.1 kHz, stereo downmix.')
PY
)
