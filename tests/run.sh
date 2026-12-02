#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# hello-smk37's tests (after scripts/bootstrap.sh):
#   the package builds                                                     app/build/hello-smk37-VERSION.fwsc
#   the controls on the simulated SMK-37                                    tests/scenarios/smk37.txt
#   the SMK-37 layer's flash tests on the package:
#     smk37_flash_test   the protected ranges (0x0-0x3FFF, 0xC0000-0xC1FFF BTIF + calibration, 0xF4000-, 0xFF000-)
#                        refused by every write path; the store and staging windows
#     smk37_ota_test     the update entry: staging at 0xBB000, an FM-1 package refused (STOCK: M-VAVE's V016 taken)
#     smk37_ldr_test     the update loader on a flash image (DUMP: your own backup): only the app area written
#     smk37_install_test the installer: the model checked on every path
# DUMP (your 1 MiB flash backup), STOCK (M-VAVE's SMK-37 Pro_016.fwsc) and FM1 (any FM-1 package) are optional,
# your own files, never committed:
#   DUMP=... STOCK=... FM1=... tests/run.sh
set -eu
cd "$(dirname "$0")/.."
OUT=build/tests
V="${VERSION:-0.1}"
mkdir -p "$OUT" build/sim
FAIL=0
run() { n="$1"; shift; if "$@" > "$OUT/$n.log" 2>&1; then echo "  ok   $n"; else echo "  FAIL $n"; tail -20 "$OUT/$n.log"; FAIL=1; fi; }
./build.sh > "$OUT/build.log" 2>&1 || { echo "  FAIL build"; tail -20 "$OUT/build.log"; exit 1; }
echo "  ok   build"
cp "app/build/hello-smk37-$V.fwsc" "$OUT/hello-smk37.fwsc"
./build.sh --host > "$OUT/build-host.log" 2>&1 || { echo "  FAIL build --host"; tail -20 "$OUT/build-host.log"; exit 1; }
app/build/host/hello-smk37_host tests/scenarios/smk37.txt build/sim > "$OUT/controls.log" 2>&1 || true
if grep -q "EXPECTATIONS FAILED\|^FAIL" "$OUT/controls.log"; then echo "  FAIL controls"; grep FAIL "$OUT/controls.log"; FAIL=1
else echo "  ok   controls (simulator; screens in build/sim)"; fi
B=base
F="-std=c11 -O1 -w -DBOARD_SMK37=1 -I$B/bsp/chip -I$B/bsp/boards/smk37"
P="$OUT/hello-smk37.fwsc"
run flash-map sh -c "cc $F -o $OUT/flash $B/tests/smk37_flash_test.c && $OUT/flash ${DUMP:-}"
if [ -n "${FM1:-}" ]; then
    run ota sh -c "cc $F -o $OUT/ota $B/tests/smk37_ota_test.c && $OUT/ota $P $FM1 ${STOCK:+\"$STOCK\"}"
    run install python3 $B/tests/smk37_install_test.py "$P" "$FM1" ${STOCK:+"$STOCK"}
else
    echo "  --   ota, install: give FM1=an-FM-1-package.fwsc (to check it is refused)"
fi
run loader sh -c "cc $F -o $OUT/ldr $B/tests/smk37_ldr_test.c && $OUT/ldr $P ${DUMP:-}"
[ "$FAIL" = 0 ] && echo "hello-smk37: all passed" || { echo "hello-smk37: FAILED"; exit 1; }
