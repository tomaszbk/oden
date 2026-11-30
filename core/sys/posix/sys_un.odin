package posix

import "core:c"

// sys/un.h = definitions for UNIX domain sockets

when ODIN_OS == .Darwin {

	sockaddr_un :: struct {
		sun_len:    c.uchar,     /* sockaddr len including nil */
		sun_family: sa_family_t, /* [PSX] address family */
		sun_path:   [104]c.char, /* [PSX] socket pathname */
	}

} else {

	sockaddr_un :: struct {
		sun_family: sa_family_t, /* [PSX] address family */
		sun_path:   [108]c.char, /* [PSX] socket pathname */
	}

}
