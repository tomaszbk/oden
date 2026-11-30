#!/usr/bin/env bash
set -eu

# The ABI comparator.
#
# Every check is "Odin agrees with the platform C compiler"
#
#   ./run.sh
#   ABI_CFLAGS=-O2 ./run.sh -o:speed

here=$(cd "$(dirname "$0")" && pwd)
: "${ODEN:=$here/../../oden}"
: "${CLANG:=clang}"
# The C side's optimisation level. An ABI is a link-time contract, so the two
# sides are built independently and either may be optimised: `ABI_CFLAGS=-O2`.
: "${ABI_CFLAGS:=}"
COMMON="-define:ODIN_TEST_FANCY=false -file -vet -strict-style -ignore-unused-defineables"

HOST_MARCH=""
C_PLATFORM_FLAGS=()
case "$(uname -s)" in
	Darwin) C_PLATFORM_FLAGS=(-arch arm64 -mmacosx-version-min=14.4) ;;
	Linux) HOST_MARCH="-microarch:x86-64" ;;
esac

# Cleaned BEFORE, not after: the generated corpus is left in place so it can be
# read after a failure. CI throws the tree away anyway.
rm -rf "$here/build"
mkdir -p "$here/build"
pushd "$here/build" > /dev/null

set -x

"$ODEN" run ../gen.odin -file $HOST_MARCH -- .

# Ask the C compiler which tiers it has, by preprocessing the generated `tiers.c`.
# The Odin side must use the same tiers or it references symbols C never emitted.
have() { $CLANG "${C_PLATFORM_FLAGS[@]}" -E tiers.c 2>/dev/null | grep -q "ABI_YES_$1" && echo true || echo false; }
TIERS="-define:ABI_TIER_GNU=$(have GNU) -define:ABI_TIER_F16=$(have F16) -define:ABI_TIER_I128=$(have I128) -define:ABI_TIER_COMPLEX=$(have COMPLEX)"

# `-w` because the corpus deliberately uses zero-length arrays and empty
# structs; both are the extensions under test.
$CLANG "${C_PLATFORM_FLAGS[@]}" $ABI_CFLAGS -c abi_corpus.c -o abi_corpus_c.o -w
"$ODEN" test abi_corpus.odin $COMMON $HOST_MARCH $TIERS "$@"

set +x

popd > /dev/null
