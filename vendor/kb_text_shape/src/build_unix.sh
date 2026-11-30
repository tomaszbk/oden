#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")"
case "$(uname -s)-$(uname -m)" in
Darwin-arm64) lib=../lib/darwin ;;
Linux-x86_64) lib=../lib ;;
*) echo "Unsupported build host" >&2; exit 1 ;;
esac

build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
mkdir -p "$lib"
"${CC:-cc}" -c -O2 -fPIC kb_text_shape.c -o "$build/kb_text_shape.o"
"${AR:-ar}" rcs "$lib/kb_text_shape.a" "$build/kb_text_shape.o"
