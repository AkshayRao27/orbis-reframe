#!/usr/bin/env bash
# Configure, build and test (ctest) orbis-reframe; -r starts it after.
# What it needs -- the dependencies, which are optional and what each turns
# on, NCNN_ROOT / ONNXRUNTIME_ROOT -- and the environment switches are in
# docs/dev-environment.md; release packages come from scripts/package.sh.
# Keep this script and that file's "Build & run" in step with CMakeLists.txt
# when the build changes.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$REPO_ROOT/build"
BUILD_TYPE="${BUILD_TYPE:-Debug}"

RUN_AFTER=0
CLEAN=0
SANITIZE=0

for arg in "$@"; do
    case "$arg" in
        -r|--run) RUN_AFTER=1 ;;
        -c|--clean) CLEAN=1 ;;
        -s|--sanitize) SANITIZE=1 ;;
        -h|--help)
            echo "Usage: $(basename "$0") [-c|--clean] [-r|--run] [-s|--sanitize]"
            echo "  -c, --clean     remove the build directory first"
            echo "  -r, --run       launch orbis-reframe after a successful build"
            echo "  -s, --sanitize  build with AddressSanitizer + UBSan, in build-sanitize/"
            echo "Env: BUILD_TYPE=Debug|Release (default: Debug)"
            exit 0
            ;;
        *)
            echo "Unknown option: $arg" >&2
            exit 1
            ;;
    esac
done

SANITIZE_ARGS=()
if [[ "$SANITIZE" -eq 1 ]]; then
    # Its own build directory, so the normal build's stays as it is. Any
    # undefined behaviour stops the program, as a memory error does.
    # Debian's GCC links --as-needed only without -fsanitize; without it
    # every OpenCV module is loaded, highgui with Qt 5 in a Qt 6 process,
    # and the tests crash inside Qt.
    BUILD_DIR="$REPO_ROOT/build-sanitize"
    flags="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
    SANITIZE_ARGS=(-DCMAKE_CXX_FLAGS="$flags"
        -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined -Wl,--as-needed")
    # Leaks aren't checked: the GPU driver and the libraries leave memory
    # at exit that isn't ours to free. CUDA (NVENC) can't start with the
    # shadow gap protected, and the export tests would skip.
    export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:protect_shadow_gap=0}"
    export UBSAN_OPTIONS="${UBSAN_OPTIONS:-print_stacktrace=1}"
fi

if [[ "$CLEAN" -eq 1 ]]; then
    rm -rf "$BUILD_DIR"
fi

cmake -B "$BUILD_DIR" -S "$REPO_ROOT" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    ${ONNXRUNTIME_ROOT:+-DONNXRUNTIME_ROOT="$ONNXRUNTIME_ROOT"} \
    ${NCNN_ROOT:+-DNCNN_ROOT="$NCNN_ROOT"} \
    "${SANITIZE_ARGS[@]}"
cmake --build "$BUILD_DIR" -j"$(nproc)"

# The tests (tests/): the edit model, the widgets on the offscreen platform,
# the readers and compositors on generated files, and the GPU paths where a
# Vulkan device is present. ctest exits non-zero on failure, so `set -e`
# fails the build. They run in parallel: no two write the same files (each
# has its own temporary folder, settings or Qt test-mode folder).
ctest --test-dir "$BUILD_DIR" --output-on-failure --no-tests=error -j"$(nproc)"

if [[ "$RUN_AFTER" -eq 1 ]]; then
    "$BUILD_DIR/orbis-reframe"
fi
