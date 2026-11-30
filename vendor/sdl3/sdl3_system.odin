package sdl3

import "core:c"

// UNIX

X11EventHook :: #type proc "c" (userdata: rawptr, xevent: rawptr /* ^xlib.XEvent */) -> bool

@(default_calling_convention="c", link_prefix="SDL_")
foreign lib {
	SetX11EventHook :: proc(callback: X11EventHook, userdata: rawptr) ---
}

// Linux

@(default_calling_convention="c", link_prefix="SDL_")
foreign lib {
	SetLinuxThreadPriority          :: proc(threadID: Sint64, priority: c.int)                        -> bool ---
	SetLinuxThreadPriorityAndPolicy :: proc(threadID: Sint64, sdlPriority: c.int, schedPolicy: c.int) -> bool ---
}

// General

Sandbox :: enum c.int {
	NONE = 0,
	UNKNOWN_CONTAINER,
	FLATPAK,
	SNAP,
	MACOS,
}

@(default_calling_convention="c", link_prefix="SDL_", require_results)
foreign lib {
	IsTablet                                   :: proc() -> bool ---
	IsTV                                       :: proc() -> bool ---
	GetSandbox                                 :: proc() -> Sandbox ---
	OnApplicationWillTerminate                 :: proc() ---
	OnApplicationDidReceiveMemoryWarning       :: proc() ---
	OnApplicationWillEnterBackground           :: proc() ---
	OnApplicationDidEnterBackground            :: proc() ---
	OnApplicationWillEnterForeground           :: proc() ---
	OnApplicationDidEnterForeground            :: proc() ---
	OnApplicationDidChangeStatusBarOrientation :: proc() ---
}
