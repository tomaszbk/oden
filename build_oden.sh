#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")"

error() {
	printf 'Error: %s\n' "$1" >&2
	exit 1
}

host="$(uname -s)/$(uname -m)"
case "$host" in
	Darwin/arm64|Linux/x86_64) ;;
	*) error "Unsupported host $host. Oden supports macOS ARM64 and Linux AMD64." ;;
esac

case "${1:-debug}" in
	debug) optimization=-g ;;
	release) optimization=-O3 ;;
	*) error "Expected debug or release." ;;
esac
[ "$#" -le 1 ] || error "Expected at most one build mode."

if [ -z "${LLVM_CONFIG:-}" ]; then
	case "$host" in
		Darwin/arm64)
			if command -v brew >/dev/null 2>&1; then
				LLVM_CONFIG="$(brew --prefix llvm@22)/bin/llvm-config"
			else
				LLVM_CONFIG=llvm-config
			fi
			;;
		Linux/x86_64) LLVM_CONFIG=llvm-config-22 ;;
	esac
fi
command -v "$LLVM_CONFIG" >/dev/null 2>&1 || error "Install LLVM 22 or set LLVM_CONFIG."

llvm_version=$("$LLVM_CONFIG" --version)
case "$llvm_version" in
	22.*) ;;
	*) error "LLVM 22 is required, found $llvm_version." ;;
esac
targets=" $("$LLVM_CONFIG" --targets-built) "
for target in X86 AArch64; do
	case "$targets" in
		*" $target "*) ;;
		*) error "LLVM is missing its $target backend." ;;
	esac
done

version=dev
if git_sha=$(git rev-parse --short HEAD 2>/dev/null); then
	version="dev-$git_sha"
fi

set --
case "$host" in
	Darwin/arm64)
		set -- -isysroot "$(xcrun --sdk macosx --show-sdk-path)" -liconv -mcpu=apple-m3
		;;
	Linux/x86_64)
		set -- "-Wl,-rpath,$("$LLVM_CONFIG" --libdir)"
		;;
esac

# llvm-config and the user flag variables supply word-separated compiler arguments.
${CXX:-clang++} src/main.cpp src/libtommath.cpp \
	-Wno-switch -Wno-macro-redefined -Wno-unused-value \
	${CPPFLAGS:-} $("$LLVM_CONFIG" --cxxflags) ${CXXFLAGS:-} \
	"-DODIN_VERSION_RAW=\"$version\"" "$optimization" "$@" \
	$("$LLVM_CONFIG" --ldflags --link-shared --libs core passes x86 aarch64 --system-libs) \
	-pthread -lm -ldl ${LDFLAGS:-} -o oden
