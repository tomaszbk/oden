package libc

// 7.27 Date and time

when ODIN_OS == .Darwin {
	foreign import libc "system:System"
} else {
	foreign import libc "system:c"
}

// We enforce 64-bit time_t and timespec as there is no reason to use 32-bit as
// we approach the 2038 problem. Windows has defaulted to this since VC8 (2005).


when ODIN_OS == .Linux || ODIN_OS == .Darwin {
	@(default_calling_convention="c")
	foreign libc {
		// 7.27.2 Time manipulation functions
		clock        :: proc() -> clock_t ---
		@(link_name=LDIFFTIME)
		difftime     :: proc(time1, time2: time_t) -> double ---
		@(link_name=LMKTIME)
		mktime       :: proc(timeptr: ^tm) -> time_t ---
		@(link_name=LTIME)
		time         :: proc(timer: ^time_t) -> time_t ---
		timespec_get :: proc(ts: ^timespec, base: int) -> int ---

		// 7.27.3 Time conversion functions
		asctime      :: proc(timeptr: ^tm) -> [^]char ---
		@(link_name=LCTIME)
		ctime        :: proc(timer: ^time_t) -> [^]char ---
		@(link_name=LGMTIME)
		gmtime       :: proc(timer: ^time_t) -> ^tm ---
		@(link_name=LLOCALTIME)
		localtime    :: proc(timer: ^time_t) -> ^tm ---
		strftime     :: proc(s: [^]char, maxsize: size_t, format: cstring, timeptr: ^tm) -> size_t ---
	}

	@(private) LDIFFTIME  :: "difftime"
	@(private) LMKTIME    :: "mktime"
	@(private) LTIME      :: "time"
	@(private) LCTIME     :: "ctime"
	@(private) LGMTIME    :: "gmtime"
	@(private) LLOCALTIME :: "localtime"

	CLOCKS_PER_SEC :: 1000000

	TIME_UTC :: 1

	time_t :: distinct i64

	clock_t :: distinct long

	timespec :: struct {
		tv_sec:  time_t,
		tv_nsec: long,
	}

	tm :: struct {
		tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst: int,
		tm_gmtoff: long,
		tm_zone: rawptr,
	}
}
