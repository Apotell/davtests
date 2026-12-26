#!/bin/sh
# Builds the copies of the 138 programs whose skips are disabled, with the settings of out/build-v2.
cd "$(dirname "$0")" || exit 1
L="<llvm>/bin"
<cmake> -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$L/clang++.exe" -DCMAKE_RC_COMPILER="$L/llvm-rc.exe" \
  -DCMAKE_MAKE_PROGRAM=<ninja> -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG -fmacro-prefix-map=<davtests>/out/coverage-report/v2/unskip/src/=<davtests>/" -DHLC_BUILD_DIR=<davtests>/build > configure.out 2>&1 || { tail -5 configure.out; exit 1; }
<ninja> -C build -j 6 -k 0 > build.out 2>&1
tail -2 build.out; ls build/bin/test_*.exe | wc -l
