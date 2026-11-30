package native_scalars

import "base:intrinsics"

small_add :: proc "contextless" (a, b: i8) -> i8 {
	return a + b
}

triangular :: proc "contextless" (n: i64) -> i64 {
	if n <= 0 {
		return 0
	}
	return n + triangular(n - 1)
}

@(export)
oden_native_scalars :: proc "c" (count: i32, high: u64, a, b, c, d, e, f: i64) -> i64 {
	result: i64
	for i := i32(0); i < count; i = i + 1 {
		if i == 1 {
			continue
		}
		if i == 4 {
			break
		}
		result = result + triangular(i64(i))
	}
	if small_add(127, 1) == -128 && high > 0x8000_0000_0000_0000 {
		return result + a - b + (c * 3 & 7) - d + e - f + 2
	} else {
		return i64(count) - 10
	}
}

trap_bool :: proc(should_trap: bool) -> bool {
	if should_trap {
		intrinsics.trap()
	}
	return true
}

when #config(NATIVE_SELF_TEST, true) {
	main :: proc() {
		if oden_native_scalars(6, 0xffff_ffff_ffff_ffff, 1, 2, 3, 4, 5, 6) != 6 {
			intrinsics.trap()
		}
		if oden_native_scalars(-2, 0, 1, 2, 3, 4, 5, 6) != -12 && trap_bool(true) {
			intrinsics.trap()
		}
	}
}
