#+private
package time

import "base:intrinsics"
@require import "core:sys/unix"

_get_tsc_frequency :: proc "contextless" () -> (freq: u64, ok: bool) {
	freq = u64(intrinsics.read_cycle_counter_frequency())
	ok = true
	return
}
