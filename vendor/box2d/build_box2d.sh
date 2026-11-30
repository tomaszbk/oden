#!/usr/bin/env sh
set -eu

case "$(uname -s)-$(uname -m)" in
Darwin-arm64) archive=box2d_darwin.a ;;
Linux-x86_64) archive=box2d_other_amd64.a ;;
*) echo "Unsupported build host" >&2; exit 1 ;;
esac

lib="$(cd "$(dirname "$0")" && pwd)/lib"
version=3.2.0
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT

mkdir -p "$lib"
curl -fLsS "https://github.com/erincatto/box2d/archive/refs/tags/v$version.tar.gz" -o "$build/source.tar.gz"
tar -xzf "$build/source.tar.gz" -C "$build"
cd "$build/box2d-$version"

for source in src/*.c; do
	object=$(basename "$source" .c).o
	"${CC:-cc}" -c -O2 -DNDEBUG -ffp-contract=off -std=gnu17 -fPIC -Iinclude -Isrc "$source" -o "$build/$object"
done
"${AR:-ar}" rcs "$build/$archive" "$build"/*.o
mv "$build/$archive" "$lib/"
