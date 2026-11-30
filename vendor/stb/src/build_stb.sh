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
for name in stb_image stb_image_write stb_image_resize2 stb_truetype stb_rect_pack stb_vorbis stb_sprintf; do
	"${CC:-cc}" -c -O2 -fPIC "$name.c" -o "$build/$name.o"
	"${AR:-ar}" rcs "$lib/$name.a" "$build/$name.o"
done
