package test_issue_8555

import "base:intrinsics"

when ODIN_ARCH == .arm64 {
	#assert(intrinsics.has_target_feature("CONTEXTIDREL2"))
	#assert(intrinsics.has_target_feature("neoversev3AE"))
}
