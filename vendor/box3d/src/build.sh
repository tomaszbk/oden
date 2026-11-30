#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")"
case "$(uname -s)-$(uname -m)" in
Darwin-arm64) lib=../lib/darwin ;;
Linux-x86_64) lib=../lib/linux-amd64 ;;
*) echo "Unsupported build host" >&2; exit 1 ;;
esac

build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
mkdir -p "$lib"
for source in src/*.c; do
	object=$(basename "$source" .c).o
	"${CC:-cc}" -c -O2 -std=c17 -fPIC -Iinclude "$source" -o "$build/$object"
done
"${AR:-ar}" rcs "$build/libbox3d.a" "$build"/*.o
mv "$build/libbox3d.a" "$lib/"
