package libc

// 7.13 Nonlocal jumps

when ODIN_OS == .Darwin {
	foreign import libc "system:System"
} else {
	foreign import libc "system:c"
}
@(default_calling_convention="c")
foreign libc {
	// 7.13.1 Save calling environment
	@(link_name=LSETJMP)
	setjmp :: proc(env: ^jmp_buf) -> int ---
}

@(default_calling_convention="c")
foreign libc {
	// 7.13.2 Restore calling environment
	@(link_name=LLONGJMP)
	longjmp :: proc(env: ^jmp_buf, val: int) -> ! ---
}

// The C99 Rationale describes jmp_buf as being an array type for backward
// compatibility. Odin does not need to honor this and couldn't as arrays in
// Odin don't decay to pointers. It is somewhat easy for us to bind this, we
// just need to ensure the structure contains enough storage with appropriate
// alignment. Since there are no types in C with an alignment larger than
// that of max_align_t, which cannot be larger than sizeof(long double) as any
// other exposed type wouldn't be valid C, the maximum alignment possible in a
// strictly conformant C implementation is 16 on the platforms we care about.
// The choice of 4096 bytes for storage of this type is more than enough on all
// relevant platforms.
jmp_buf :: struct #align(16) { _: [4096]char, }

@(private) LSETJMP  :: "setjmp"
@(private) LLONGJMP :: "longjmp"
