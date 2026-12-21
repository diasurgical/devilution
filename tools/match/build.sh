#!/bin/bash
# build.sh VER OUTDIR [SRCDIR] [make arguments...]
#
# Copies the tracked files of SRCDIR (default: this repository, with its uncommitted changes) to OUTDIR and builds
# VER there with MakefileVC (MAP=1, PE_TIMESTAMP=1, the retail libraries), leaving the source tree untouched.
# VER: 100 102 103 104 105 107 108 109 109b, with an "s" for Spawn (100s 108s 109s 109bs), or hf100 / hf101.
# Paths: TOOLCHAIN (the riivaaja bundle, default ~/Downloads/toolchain). It needs MSDEV42/REDIST/ANSI/MSVCRT40.DLL for
# 1.00's import order and the DirectX 7 ddraw.h and dsound.h in psdk2000-11/include for 1.09 (SDK_INC_DIR overrides).
set -e
VER=$1; OUT=$2; SRC=${3:-$(cd "$(dirname "$0")/../.." && pwd)}; shift 3 2>/dev/null || shift $#
T=${TOOLCHAIN:-$HOME/Downloads/toolchain}
export WINEDEBUG=-all
rm -rf "$OUT"; mkdir -p "$OUT"
(cd "$SRC" && git ls-files -z | xargs -0 cp --parents -t "$OUT")
# DiabloUI's makefile links diabloui.res, which is not tracked
[ -f "$SRC/DiabloUI/diabloui.res" ] && cp "$SRC/DiabloUI/diabloui.res" "$OUT/DiabloUI/"
case $VER in
	hf100) ARGS="HELLFIRE=1 HELLFIRE_VERSION=100" ;;
	hf101) ARGS="HELLFIRE=1" ;;
	*s) ARGS="VERSION=${VER%s} SPAWN=1" ;;
	*) ARGS="VERSION=$VER" ;;
esac
case $VER in 109|109s) ARGS="$ARGS SDK_INC_DIR=${SDK_INC_DIR:-$T/toolchain/psdk2000-11/include}" ;; esac
# the Platform SDK import libraries are 1.09's (LINK 4.20 cannot read them, and 1.05-1.08 used VC5's own)
case $VER in 109*) ARGS="$ARGS SDK_LIB_DIR=$T/golden/lib/psdk2000-11" ;; esac
cd "$OUT"
make -f MakefileVC MAP=1 PE_TIMESTAMP=1 \
	VS6_DIR=$T/toolchain/VS6 VC5_DIR=$T/toolchain/DevStudio_5.10/VC VC50_DIR=$T/toolchain/DevStudio_5.00/VC \
	VC42_DIR=$T/toolchain/MSDEV42 MSVCRT_DIR=$T/toolchain/DevStudio_5.10/VC/redist \
	PKWARE_LIB=$T/golden/lib/IMPLODE.LIB $ARGS "$@" > build.log 2>&1 \
	|| { echo "build failed: $OUT/build.log" >&2; grep -m5 -i " error \|fatal" build.log >&2; exit 1; }
