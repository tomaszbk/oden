package sdl3

SDL3_WASM_LIB :: #config(SDL3_WASM_LIB, "env.o")

@(export) foreign import lib { "system:SDL3" }