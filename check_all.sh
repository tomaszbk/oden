#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")"
compiler=${ODEN:-./oden}
if [ "$#" -eq 0 ]; then
	case "$(uname -s)/$(uname -m)" in
		Darwin/arm64) set -- darwin_arm64 ;;
		Linux/x86_64) set -- linux_amd64 ;;
		*) printf 'Pass a supported target explicitly.\n' >&2; exit 1 ;;
	esac
fi
for target do
	"$compiler" check examples/demo "-target:$target"
	"$compiler" check examples/all -vet -strict-style "-target:$target"
	"$compiler" check examples/all/sdl3 -vet -strict-style -no-entry-point "-target:$target"
done
