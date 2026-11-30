package libc

// 7.26 Threads

thrd_start_t :: proc "c" (rawptr) -> int
tss_dtor_t   :: proc "c" (rawptr)



// GLIBC and MUSL compatible constants and types.
when ODIN_OS == .Linux {
	foreign import libc {
		"system:c",
		"system:pthread",
	}

	thrd_success        :: 0
	thrd_busy           :: 1
	thrd_error          :: 2
	thrd_nomem          :: 3
	thrd_timedout       :: 4

	mtx_plain       :: 0
	mtx_recursive   :: 1
	mtx_timed       :: 2

	TSS_DTOR_ITERATIONS :: 4

	once_flag           :: distinct int
	thrd_t              :: distinct ulong
	tss_t               :: distinct uint
	cnd_t           :: struct #raw_union { _: [12]int, _: [12 * size_of(int) / size_of(rawptr)]rawptr, }
	mtx_t           :: struct #raw_union { _: [10 when size_of(long) == 8 else 6]int, _: [5 when size_of(long) == 8 else 6]rawptr, }

	@(default_calling_convention="c")
	foreign libc {
		// 7.26.2 Initialization functions
		@(synchronizes=.Acquire)
		call_once     :: proc(flag: ^once_flag, func: proc "c" ()) ---

		// 7.26.3 Condition variable functions
		cnd_broadcast :: proc(cond: ^cnd_t) -> int ---
		cnd_destroy   :: proc(cond: ^cnd_t) ---
		cnd_init      :: proc(cond: ^cnd_t) -> int ---
		cnd_signal    :: proc(cond: ^cnd_t) -> int ---
		cnd_timedwait :: proc(cond: ^cnd_t, mtx: ^mtx_t, ts: ^timespec) -> int ---
		cnd_wait      :: proc(cond: ^cnd_t, mtx: ^mtx_t) -> int ---
		
		// 7.26.4 Mutex functions
		mtx_destroy   :: proc(mtx: ^mtx_t) ---
		mtx_init      :: proc(mtx: ^mtx_t, type: int) -> int ---
		@(synchronizes=.Acquire)
		mtx_lock      :: proc(mtx: ^mtx_t) -> int ---
		@(synchronizes=.Acquire)
		mtx_timedlock :: proc(mtx: ^mtx_t, ts: ^timespec) -> int ---
		@(synchronizes=.Acquire)
		mtx_trylock   :: proc(mtx: ^mtx_t) -> int ---
		@(synchronizes=.Release)
		mtx_unlock    :: proc(mtx: ^mtx_t) -> int ---

		// 7.26.5 Thread functions
		@(synchronizes=.Release)
		thrd_create   :: proc(thr: ^thrd_t, func: thrd_start_t, arg: rawptr) -> int ---
		thrd_current  :: proc() -> thrd_t ---
		thrd_detach   :: proc(thr: thrd_t) -> int ---
		thrd_equal    :: proc(lhs, rhs: thrd_t) -> int ---
		thrd_exit     :: proc(res: int) -> ! ---
		@(synchronizes=.Acquire)
		thrd_join     :: proc(thr: thrd_t, res: ^int) -> int ---
		thrd_sleep    :: proc(duration, remaining: ^timespec) -> int ---
		thrd_yield    :: proc() ---

		// 7.26.6 Thread-specific storage functions
		tss_create    :: proc(key: ^tss_t, dtor: tss_dtor_t) -> int ---
		tss_delete    :: proc(key: tss_t) ---
		tss_get       :: proc(key: tss_t) -> rawptr ---
		tss_set       :: proc(key: tss_t, val: rawptr) -> int ---
	}
}


when ODIN_OS == .Darwin {
	// TODO: find out what this is meant to be!
}
