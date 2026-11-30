// Bindings for [[ Box2D ; https://box2d.org ]].
package vendor_box2d

// Box2D selects AVX2 or SSE2 at run time on Linux.
@(private)
LIB_PATH :: "lib/box2d_darwin.a" when ODIN_OS == .Darwin else "lib/box2d_other_amd64.a"

when !#exists(LIB_PATH) {
	#panic("Could not find the compiled box2d libraries at \"" + LIB_PATH + "\", they can be compiled by running `\"" + ODIN_ROOT + "vendor/box2d/build_box2d.sh\"`")
}
