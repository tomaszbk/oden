#+private
package sync

import "core:sys/darwin"
import "core:sys/posix"
import "core:time"

_futex_wait :: proc "contextless" (f: ^Futex, expected: u32) -> bool {
	return _futex_wait_with_timeout(f, expected, 0)
}

_futex_wait_with_timeout :: proc "contextless" (f: ^Futex, expected: u32, duration: time.Duration) -> bool {
	result: i32
	if duration > 0 {
		result = darwin.os_sync_wait_on_address_with_timeout(f, u64(expected), size_of(Futex), {}, .MACH_ABSOLUTE_TIME, u64(duration))
	} else {
		result = darwin.os_sync_wait_on_address(f, u64(expected), size_of(Futex), {})
	}
	if result >= 0 {
		return true
	}
	#partial switch posix.Errno(darwin.errno()) {
	case .EINTR, .EFAULT:
		return true
	case .ETIMEDOUT:
		return false
	case:
		panic_contextless("darwin.os_sync_wait_on_address failure")
	}
}

_futex_signal :: proc "contextless" (f: ^Futex) {
	for {
		if darwin.os_sync_wake_by_address_any(f, size_of(Futex), {}) >= 0 {
			return
		}
		#partial switch posix.Errno(darwin.errno()) {
		case .EINTR:
			continue
		case .ENOENT, .EFAULT:
			return
		case:
			panic_contextless("darwin.os_sync_wake_by_address_any failure")
		}
	}
}

_futex_broadcast :: proc "contextless" (f: ^Futex) {
	for {
		if darwin.os_sync_wake_by_address_all(f, size_of(Futex), {}) >= 0 {
			return
		}
		#partial switch posix.Errno(darwin.errno()) {
		case .EINTR:
			continue
		case .ENOENT, .EFAULT:
			return
		case:
			panic_contextless("darwin.os_sync_wake_by_address_all failure")
		}
	}
}
