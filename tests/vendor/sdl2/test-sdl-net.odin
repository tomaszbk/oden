package test_vendor_sdl2

import "core:log"
import "core:testing"
import NET "vendor:sdl2/net"

// Links `vendor:sdl2/net` and prints its version as a line `VERSION SDL2_net <version>`. On Windows it must be the version the
// bindings were written for.

@(test)
test_sdl_net :: proc(t: ^testing.T) {
	linked := NET.Linked_Version()
	log.infof("VERSION SDL2_net %v.%v.%v", linked.major, linked.minor, linked.patch)


	testing.expect_value(t, NET.Init(), 0)
	NET.Quit()
}
