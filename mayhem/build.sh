#!/usr/bin/env bash
#
# mayhem/build.sh — builds upstream's spotify-qt-lib (lib/, the app's non-GUI core) twice through
# the wrapper project mayhem/CMakeLists.txt:
#   1) sanitized + DWARF-3 for the 10 libFuzzer harnesses in mayhem/harnesses/ (+ -standalone
#      reproducers), binaries in /mayhem/<target>;
#   2) with normal flags + upstream's doctest suite (lib/test) for mayhem/test.sh.
# Qt 6 comes from apt (qt6-base-dev), installed by mayhem/Dockerfile. Nothing is fetched here.
# Build dirs are mayhem/build-fuzz and mayhem/build-tests (gitignored by upstream's `*build-*`).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# 1) Fuzz build: the library AND the harnesses instrumented (ASan+UBSan halting, SanCov).
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake -S mayhem -B mayhem/build-fuzz -G Ninja \
  -DFUZZ=ON \
  -DFUZZ_ENGINE="$LIB_FUZZING_ENGINE" \
  -DSTANDALONE_MAIN="$STANDALONE_FUZZ_MAIN" \
  -DLSAN_OFF="$SRC/mayhem/lsan_off.cc" \
  -DFUZZ_OUT="$SRC" \
  -DCMAKE_C_FLAGS="$FUZZ_FLAGS" \
  -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS"
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS"

# 2) Test build: upstream's doctest suite, normal flags (independent of the sanitized build).
cmake -S mayhem -B mayhem/build-tests -G Ninja \
  -DUSE_TESTS=ON \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" \
  -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build-tests -j"$MAYHEM_JOBS" --target spotify-qt-lib-test

ls -l "$SRC"/fuzz_* mayhem/build-tests/lib/test/spotify-qt-lib-test
