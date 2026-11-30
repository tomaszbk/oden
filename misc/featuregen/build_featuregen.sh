#!/usr/bin/env bash

set -eu

LLVM_CONFIG=${LLVM_CONFIG:-llvm-config}
if [[ $("$LLVM_CONFIG" --version) != 22.* ]]; then
    echo "LLVM_CONFIG must point to LLVM 22" >&2
    exit 1
fi

cd "$(dirname "$0")"
helper_dir=$(mktemp -d)
trap 'rm -rf "$helper_dir"' EXIT

# llvm-config supplies word-separated compiler arguments.
${CXX:-clang++} $("$LLVM_CONFIG" --cxxflags) featuregen.cpp \
    $("$LLVM_CONFIG" --ldflags --link-shared --libs x86 aarch64 --system-libs) \
    -o "$helper_dir/featuregen"
python3 featuregen.py "$("$LLVM_CONFIG" --bindir)/llc" "$helper_dir/featuregen"
