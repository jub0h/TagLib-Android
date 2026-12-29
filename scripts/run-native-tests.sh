#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd -- "$script_dir/.." && pwd)"
build_dir="${TAGLIB_ANDROID_NATIVE_BUILD_DIR:-${RUNNER_TEMP:-${TMPDIR:-/tmp}}/taglib-android-native-tests}"
build_jobs="${TAGLIB_ANDROID_NATIVE_BUILD_JOBS:-2}"
c_compiler="${TAGLIB_ANDROID_NATIVE_C_COMPILER:-clang}"
cxx_compiler="${TAGLIB_ANDROID_NATIVE_CXX_COMPILER:-clang++}"

for tool in cmake ninja python3 "$c_compiler" "$cxx_compiler"; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required native test tool was not found: %s\n' "$tool" >&2
        exit 1
    fi
done

printf '%s\n' "Native test toolchain:"
cmake --version
ninja --version
python3 --version
"$c_compiler" --version
"$cxx_compiler" --version

cmake -S "$repo_root/tests/native" -B "$build_dir" -G Ninja \
    -DCMAKE_C_COMPILER="$c_compiler" \
    -DCMAKE_CXX_COMPILER="$cxx_compiler" \
    -DTAGLIB_ANDROID_ENABLE_SANITIZERS=ON \
    -DTAGLIB_ANDROID_BUILD_FUZZERS=OFF \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo

cmake --build "$build_dir" --parallel "$build_jobs"
ctest --test-dir "$build_dir" --output-on-failure --no-tests=error
