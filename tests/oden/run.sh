#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")/../.."
compiler=${ODEN:-./oden}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

expect_failure() {
	expected=$1
	shift
	if "$compiler" "$@" >"$tmp/result" 2>&1; then
		printf 'Unexpected success: %s\n' "$*" >&2
		exit 1
	fi
	if ! grep -F -- "$expected" "$tmp/result" >/dev/null; then
		cat "$tmp/result" >&2
		exit 1
	fi
}

targets=$("$compiler" check examples/demo '-target:?' 2>&1 || :)
actual=$(printf '%s\n' "$targets" | awk 'NF == 1 { print $1 }')
expected=$(printf '%s\n' darwin_arm64 linux_amd64)
if [ "$actual" != "$expected" ]; then
	printf 'Unexpected target list:\n%s\n' "$targets" >&2
	exit 1
fi
for target in darwin_amd64 linux_arm64 linux_i386 windows_amd64 freebsd_amd64 wasi_wasm32; do
	expect_failure "$target" check examples/demo "-target:$target"
done
expect_failure 'apple-m2' build examples/demo -target:darwin_arm64 -microarch:apple-m2

expect_failure 'macOS deployment requires version 14.4 or newer' check examples/demo \
	-target:darwin_arm64 -minimum-os-version:14.3

cat >"$tmp/legacy.odin" <<'ODEN'
package fixture

import "core:runtime"

main :: proc() { _ = runtime.Type_Info }
ODEN
expect_failure 'runtime' check "$tmp/legacy.odin" -file

cat >"$tmp/legacy.odin" <<'ODEN'
package fixture

Aligned :: struct #field_align(4) { field: u8 }

main :: proc() { _ = size_of(Aligned) }
ODEN
expect_failure 'field_align' check "$tmp/legacy.odin" -file

cat >"$tmp/legacy.odin" <<'ODEN'
package fixture

main :: proc() { _ = 1 notin i32(0)..=3 }
ODEN
expect_failure 'notin' check "$tmp/legacy.odin" -file

cat >"$tmp/legacy.odin" <<'ODEN'
package fixture

import "base:runtime"

main :: proc() { _ = type_info_of(int).variant.(runtime.Type_Info_Integer) }
ODEN
expect_failure 'not a variant' check "$tmp/legacy.odin" -file

cat >"$tmp/legacy.odin" <<'ODEN'
#+feature using-stmt
package fixture

main :: proc() {}
ODEN
expect_failure 'Invalid feature flag name: using-stmt' check "$tmp/legacy.odin" -file

cat >"$tmp/legacy.odin" <<'ODEN'
package fixture

Point :: struct { x: int }

main :: proc() {
	p := Point{1}
	using p
}
ODEN
expect_failure "'using' statements have been removed" check "$tmp/legacy.odin" -file

"$compiler" test tests/issues/test_type_info_variant -out:"$tmp/type-info"
