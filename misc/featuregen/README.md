# Feature generation

Generate the LLVM 22 CPU and feature tables for Linux AMD64 and macOS ARM64.
The generator keeps 64-bit x86 processors and Apple M3 or newer processors
recognized by LLVM.

Run from the checkout root with LLVM 22 and Python 3 installed.

```sh
LLVM_CONFIG=llvm-config-22 ./misc/featuregen/build_featuregen.sh > /tmp/oden-features.cpp
diff -u src/build_settings_microarch.cpp /tmp/oden-features.cpp
```

Review the generated table before replacing `src/build_settings_microarch.cpp`.
