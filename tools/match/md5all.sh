#!/bin/bash
# md5all.sh OUTDIR [ID...]: build every byte-identical version from this tree and check its md5 against retail's.
# Each build gets its own copy of the tree (OUTDIR/ID) and Wine prefix (OUTDIR/wine-ID, about 1 GB each), JOBS (4) at once.
# The toolchains come from the environment, with MakefileVC's names (see "Byte-identical builds" in docs/MATCHING.md):
#   VS6_DIR VC5_DIR VC42_DIR MSVCRT_DIR SDK_LIB_DIR SDK_INC_DIR PKWARE_LIB, C2_DLL (VC6 SP3's, for 1.08) and VC50_DIR (VC5 RTM, for Hellfire 1.00)
# Two runs' objects can be compared afterwards: tools/match/objcmp.py OUT_A/ID OUT_B/ID
[ $# -gt 0 ] || { sed -n '2,7s/^# //p' "$0"; exit 2; }
for v in VS6_DIR VC5_DIR VC42_DIR MSVCRT_DIR SDK_LIB_DIR SDK_INC_DIR PKWARE_LIB C2_DLL VC50_DIR; do [ -e "${!v}" ] || { echo "$v is not set to an existing path"; exit 2; }; done
repo=$(cd "$(dirname "$0")/../.." && pwd); mkdir -p "$1"; out=$(cd "$1" && pwd); shift
crt=MSVCRT_DIR=$MSVCRT_DIR lib=SDK_LIB_DIR=$SDK_LIB_DIR inc=SDK_INC_DIR=$SDK_INC_DIR c2=C2_DLL=$C2_DLL rtm=VC50_DIR=$VC50_DIR
one() {
	id=$1 want=$2; shift 2
	mkdir -p "$out/$id"
	rsync -a --delete --exclude=/private --exclude=/.git --exclude='/Source/*.obj' --exclude='/*.pch' --exclude='/*.pdb' --exclude='/*.idb' \
		--exclude='/*.res' --exclude='/*.exe' --exclude='/vc*lib' --exclude='/vc*link' "$repo/" "$out/$id/"
	cd "$out/$id" || return 1
	rm -f ./*.pch ./*.pdb ./*.idb ./*.res ./*.exe Source/*.obj
	export WINEPREFIX=$out/wine-$id WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
	wineboot >/dev/null 2>&1
	make -f MakefileVC "$@" PE_TIMESTAMP=1 VS6_DIR="$VS6_DIR" VC5_DIR="$VC5_DIR" VC42_DIR="$VC42_DIR" PKWARE_LIB="$PKWARE_LIB" >"$out/$id.log" 2>&1
	ok=$?; wineserver -k 2>/dev/null || wineboot -k >/dev/null 2>&1
	[ $ok = 0 ] || { echo "$id: build failed, see $out/$id.log"; return 1; }
	md5=$(md5sum Diablo.exe | cut -d' ' -f1)
	[ "$md5" = "$want" ] && echo "$id: identical" || { echo "$id: DIFFERS, $md5"; return 1; }
}
exec </dev/null
fail=0 pids=()
while read -r id md5 vars; do
	[ $# = 0 ] || [[ " $* " = *" $id "* ]] || continue
	while [ "$(jobs -rp | wc -l)" -ge "${JOBS:-4}" ]; do wait -n; done
	args=(); for v in $vars; do case $v in crt | lib | inc | c2 | rtm) args+=("${!v}");; *) args+=("$v");; esac; done
	one "$id" "$md5" "${args[@]}" &
	pids+=($!)
done < <(cat <<'EOF'
1.00 6f0c02aaf2b29b1c17947ae15f4b82ee VERSION=100
1.02 040c81eb1666d66bd900351cb01de10e VERSION=102 crt lib
1.03 378ff4fe861032702520bce313c1650c VERSION=103 crt lib
1.04 907201801202d7a21d47e8bdab31ac26 VERSION=104 crt lib
1.05 a353e8ebced6054b4d25d6dd821bd00f VERSION=105 crt lib
1.07 6d86757a5ef2ab91d32c7e01478d4c8f VERSION=107 crt lib
1.08 8c5859e70e16849512c84af3d76e26ee VERSION=108 crt lib c2
1.09 0d1a2b10f8b7fc1a388109bd8abf05d1 VERSION=109 crt lib inc
1.09b da62d5cd8bd71a0b66e6d4ef7a111233 crt lib
spawn-1.00 decfee78d88ad4b00193a646d15e81db SPAWN=1 VERSION=100 crt
spawn-1.08 fb0ed4bf843cc73dcc841d4e8ed3c6aa SPAWN=1 VERSION=108 crt lib c2
spawn-1.09 922e23864c4659856bb146a8fb6ae50d SPAWN=1 VERSION=109 crt lib inc
spawn-1.09b 93f09fb1f796d8370fde4d9665e70b74 SPAWN=1 crt lib
hellfire-1.00 1448558ef7570387a477c7c7c3691c29 HELLFIRE=100 crt inc rtm
hellfire-1.01 2c013cbaaf6c7f65171aa5124bec4c50 HELLFIRE=1 crt inc
EOF
)
for p in "${pids[@]}"; do wait "$p" || fail=1; done
exit $fail
