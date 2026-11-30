#!/bin/sh
set -eu

compiler=${1:-./oden}
fixtures=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
native_tmp=$(mktemp -d)
trap 'rm -rf "$native_tmp"' EXIT HUP INT TERM

"$compiler" run "$fixtures/scalars.odin" -file -backend:native -out:"$native_tmp/native app"
"$compiler" build "$fixtures/scalars.odin" -file -backend:native -build-mode:asm \
	-out:"$native_tmp/scalars.s"
grep -q '^[[:space:]]*\.globl _oden_native_scalars$' "$native_tmp/scalars.s"
grep -q '^[[:space:]]*bl Loden_proc_' "$native_tmp/scalars.s"

"$compiler" build "$fixtures/scalars.odin" -file -backend:native -build-mode:obj \
	-define:NATIVE_SELF_TEST=false -out:"$native_tmp/scalars.o"
/usr/bin/xcrun vtool -show-build "$native_tmp/scalars.o" | grep -Eq 'minos[[:space:]]+14\.4'
/usr/bin/xcrun --sdk macosx clang -mmacosx-version-min=14.4 -x c - -x none "$native_tmp/scalars.o" -o "$native_tmp/harness" <<'EOF'
#include <stdint.h>

extern int64_t oden_native_scalars(int32_t, uint64_t, int64_t, int64_t, int64_t,
                                   int64_t, int64_t, int64_t);

int main(void) {
    if (oden_native_scalars(6, UINT64_MAX, 1, 2, 3, 4, 5, 6) != 6) return 1;
    if (oden_native_scalars(-2, 0, 1, 2, 3, 4, 5, 6) != -12) return 2;
    return 0;
}
EOF
"$native_tmp/harness"

if "$compiler" build "$fixtures/unsupported.odin" -file -backend:native \
	-out:"$native_tmp/scalars.s" >"$native_tmp/diagnostic" 2>&1; then
	printf '%s\n' 'The native backend unexpectedly accepted an array.' >&2
	exit 1
fi
grep -q 'native backend does not support' "$native_tmp/diagnostic"
grep -q '^[[:space:]]*\.globl _oden_native_scalars$' "$native_tmp/scalars.s"

if "$compiler" build "$fixtures/scalars.odin" -file -backend:native -build-mode:llvm-ir \
	>"$native_tmp/diagnostic" 2>&1; then
	printf '%s\n' 'The native backend unexpectedly accepted LLVM IR output.' >&2
	exit 1
fi
grep -q 'supports only executable, object, and assembly output' "$native_tmp/diagnostic"

if "$compiler" build "$fixtures/scalars.odin" -file -backend:native -target:linux_amd64 \
	>"$native_tmp/diagnostic" 2>&1; then
	printf '%s\n' 'The native backend unexpectedly accepted a Linux target.' >&2
	exit 1
fi
grep -q 'requires the darwin_arm64 target' "$native_tmp/diagnostic"

if "$compiler" build "$fixtures/scalars.odin" -file -backend:native -build-mode:test \
	>"$native_tmp/diagnostic" 2>&1; then
	printf '%s\n' 'The native backend unexpectedly accepted test output.' >&2
	exit 1
fi
grep -q 'does not support test builds' "$native_tmp/diagnostic"
