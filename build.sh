#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# hello-smk37: the SMK-37 Pro package, or the host simulator with --host.
#   ./build.sh            app/build/hello-smk37-VERSION.fwsc, identity SMK-37 Pro_9XY from VERSION X.Y (0.1: _901)
#   ./build.sh --host     the simulator: app/build/host/hello-smk37_host tests/scenarios/smk37.txt OUTDIR
#   MODEL=elite|mke       another SMK model (untested)
set -e
cd "$(dirname "$0")"
[ -f base/.hello-smk37 ] || { echo "first: scripts/bootstrap.sh"; exit 1; }
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}" AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
VERSION="${VERSION:-0.1}"
case " $* " in
    *" --host "*|*" --web "*) BOARD=smk37 exec python3 base/tools/build.py app "$@" ;;
    *) BOARD=smk37 exec python3 base/tools/build.py app --release "$VERSION" "$@" ;;
esac
