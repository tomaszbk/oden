# Oden

Oden is an independent fork of the [Odin programming language](https://odin-lang.org/).
Its platform surface is limited to macOS 14.4+ on Apple M3 or newer and Linux AMD64.
The source retains Odin's license and attribution.

| Platform | Target | Code generation |
| --- | --- | --- |
| macOS 14.4+, Apple M3 or newer | `darwin_arm64` | LLVM and an experimental native backend |
| Linux, x86-64 | `linux_amd64` | LLVM |

Oden uses `.odin` source files. It removes historical spelling and import aliases from the
compiler. Use `not_in`, `#min_field_align(...)`, and `base:runtime`. Qualify member access
explicitly in code that previously used standalone `using` statements or procedure parameters.

## Build

Install LLVM 22 and Clang. On macOS, install Xcode Command Line Tools and Homebrew's
`llvm@22`. On Linux, install LLVM 22 development files and the system C/C++ toolchain.
Set `LLVM_CONFIG` to the installation's `llvm-config` if it lives outside the default path.

```sh
make debug
./oden run examples/demo
./tests/oden/run.sh
```

Use `make release` for an optimized build of the compiler. Git LFS supplies prebuilt vendor
libraries if you need them. To check the full examples, build the native vendor archives first.
Keep the compiler next to the repository's library collections or set `ODIN_ROOT` to their
parent directory. For sanitizer runs on macOS, point `ODIN_CLANG_PATH` at LLVM 22's
`clang` so the compiler and its sanitizer runtime use the same version.

## Native macOS backend

Select `-backend:native` to exercise the experimental compiler path. It starts from the
checked source and emits AArch64 assembly directly. The system toolchain assembles and links
the result. A program outside the supported subset gets a compiler diagnostic. LLVM remains
the default backend and the bootstrap compiler links LLVM 22.

The current subset includes scalar integers and booleans, locals, branches, loops, direct
calls, and scalar C exports in object files. It supports executable, Mach-O object, and
assembly output.

```sh
./oden run tests/native/scalars.odin -file -backend:native
sh tests/native/check.sh ./oden
```

## Upstream

The fork starts from [Odin commit b15c91427](https://github.com/odin-lang/Odin/commit/b15c91427ab14c393efc0f09523b30b64c2f3b42).
Odin's [language overview](https://odin-lang.org/docs/overview/) describes the shared language
syntax. Oden's current CLI and target list come from `./oden help` and `-target:?`.
