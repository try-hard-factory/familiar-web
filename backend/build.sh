#!/usr/bin/env bash
# Build helper for the telemetry backend.
#
# Usage: ./build.sh [mode] [compiler] [generator] [jobs] [--clean] [--test]
#
# Every argument is optional and ORDER DOESN'T MATTER - each one is
# recognised by what it is, not by its position:
#
#   mode       release | debug | asan                   (default: debug)
#   compiler   gcc | clang                              (default: whatever
#              /usr/bin/c++ points at)
#   generator  ninja | make                             (default: ninja if
#              installed, else make)
#   jobs       number 1-99, e.g. 8                      (default: nproc)
#   --clean    wipe this build directory and reconfigure from scratch
#   --test     run the suite after a successful build
#   --no-tests configure with TELEMETRY_BUILD_TESTS=OFF
#
# So all of these work:
#   ./build.sh
#   ./build.sh release --test
#   ./build.sh asan clang ninja 8 --test
#
# Anything else is an error: Invalid flag <...>.
#
# Build directories, one per configuration so they never fight over a
# cached CMake config:
#   release -> build/        (CMAKE_BUILD_TYPE=Release)
#   debug   -> build_debug/  (CMAKE_BUILD_TYPE=Debug)
#   asan    -> build_asan/   (CMAKE_BUILD_TYPE=Debug + ASan/UBSan)
#
# Naming an explicit compiler appends a suffix: `./build.sh debug clang`
# builds in build_debug_clang/, leaving build_debug/ untouched - CMake
# caches the compiler in its own config and never re-checks it, so
# sharing one directory would force a full rebuild on every switch.
#
# Deliberately NOT the same script as the desktop app's: that one knows
# about Qt, coverage and a GoogleTest suite linked into the app binary,
# none of which exist here, and this project is built and deployed on its
# own (see CMakeLists.txt's own note).
#
# Also (re)points ./compile_commands.json at whatever was configured
# last, for clangd/ccls and clang-tidy.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

usage() {
    sed -n '2,24p' "$0" | sed 's/^# \?//'
    exit 1
}

MODE="debug"
COMPILER=""
GENERATOR=""
GENERATOR_EXPLICIT=0
JOBS="${JOBS:-$(nproc)}"
CLEAN=0
RUN_TESTS=0
BUILD_TESTS="ON"

for arg in "$@"; do
    case "$arg" in
        release | debug | asan) MODE="$arg" ;;
        gcc | clang) COMPILER="$arg" ;;
        ninja) GENERATOR="Ninja" GENERATOR_EXPLICIT=1 ;;
        make) GENERATOR="Unix Makefiles" GENERATOR_EXPLICIT=1 ;;
        --clean) CLEAN=1 ;;
        --test | --tests) RUN_TESTS=1 ;;
        --no-tests) BUILD_TESTS="OFF" ;;
        -h | --help) usage ;;
        [[:digit:]] | [[:digit:]][[:digit:]]) JOBS="$arg" ;;
        *)
            echo -e "\n\033[0;31m    Invalid flag <${arg}>\033[0m\n" >&2
            exit 1
            ;;
    esac
done

if [ "$RUN_TESTS" = "1" ] && [ "$BUILD_TESTS" = "OFF" ]; then
    echo "error: --test and --no-tests contradict each other." >&2
    exit 1
fi

# Picks the newest gcc/g++ (or clang/clang++) major-version pair that has
# BOTH halves present, rather than trusting the unversioned name on PATH:
# on a machine with several versions installed side by side the
# unversioned name is not guaranteed to be the newest. Same function as
# the desktop app's build.sh, kept so both pick the same toolchain.
# Falls back to the unversioned pair if no versioned one exists at all.
find_newest_pair() {
    local cc_name="$1" cxx_name="$2"
    local best_ver=-1 best_cxx="" best_cc=""
    local cxx ver cc_candidate
    for cxx in /usr/bin/"$cxx_name"-*; do
        [ -x "$cxx" ] || continue
        ver="${cxx##*"$cxx_name"-}"
        case "$ver" in
            '' | *[!0-9]*) continue ;;
        esac
        cc_candidate="/usr/bin/$cc_name-$ver"
        [ -x "$cc_candidate" ] || continue
        if [ "$ver" -gt "$best_ver" ]; then
            best_ver="$ver"
            best_cxx="$cxx"
            best_cc="$cc_candidate"
        fi
    done
    if [ -z "$best_cxx" ]; then
        command -v "$cxx_name" >/dev/null 2>&1 &&
            command -v "$cc_name" >/dev/null 2>&1 || return 1
        best_cxx="$(command -v "$cxx_name")"
        best_cc="$(command -v "$cc_name")"
    fi
    echo "$best_cc" "$best_cxx"
}

case "$MODE" in
    release)
        BUILD_DIR="build"
        CMAKE_ARGS=(-DCMAKE_BUILD_TYPE=Release)
        ;;
    debug)
        BUILD_DIR="build_debug"
        CMAKE_ARGS=(-DCMAKE_BUILD_TYPE=Debug)
        ;;
    asan)
        BUILD_DIR="build_asan"
        # Worth having here even though the app has its own: this code
        # hand-parses addresses (netmask.cpp), hands raw pointers to
        # SQLite and answers several threads at once, which is the
        # combination ASan and UBSan are actually good at.
        #
        # sqlite3.c is third-party C compiled into this tree, so the
        # flags land on it too - no suppression file is shipped, and if
        # it ever reports something there, that is the place to add one.
        CMAKE_ARGS=(
            -DCMAKE_BUILD_TYPE=Debug
            "-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer"
            "-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
            "-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined"
        )
        ;;
esac

CMAKE_ARGS+=("-DTELEMETRY_BUILD_TESTS=${BUILD_TESTS}")

if [ -n "$COMPILER" ]; then
    BUILD_DIR="${BUILD_DIR}_${COMPILER}"
    case "$COMPILER" in
        gcc) PAIR="$(find_newest_pair gcc g++)" || PAIR="" ;;
        clang) PAIR="$(find_newest_pair clang clang++)" || PAIR="" ;;
    esac
    if [ -z "$PAIR" ]; then
        echo "error: no usable $COMPILER toolchain found." >&2
        exit 1
    fi
    read -r CC_BIN CXX_BIN <<<"$PAIR"
    echo "==> [$MODE] Compiler: $CXX_BIN / $CC_BIN"
    CMAKE_ARGS+=(-DCMAKE_C_COMPILER="$CC_BIN" -DCMAKE_CXX_COMPILER="$CXX_BIN")
fi

# Ninja by default - faster on the incremental rebuilds that dominate
# day-to-day work. Falls back rather than failing when it isn't
# installed: a build helper shouldn't refuse to work over a preference
# the caller never expressed.
if [ "$GENERATOR_EXPLICIT" = "0" ]; then
    if command -v ninja >/dev/null 2>&1; then
        GENERATOR="Ninja"
    else
        GENERATOR="Unix Makefiles"
    fi
fi

if [ "$GENERATOR" = "Ninja" ] && ! command -v ninja >/dev/null 2>&1; then
    echo "error: ninja requested but not installed." >&2
    exit 1
fi

# CMake refuses to switch generator inside an existing build tree, and
# its own error doesn't say what to do about it.
if [ "$CLEAN" = "0" ] && [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
    CACHED="$(sed -n 's/^CMAKE_GENERATOR:INTERNAL=//p' "$BUILD_DIR/CMakeCache.txt")"
    if [ -n "$CACHED" ] && [ "$CACHED" != "$GENERATOR" ]; then
        if [ "$GENERATOR_EXPLICIT" = "1" ]; then
            echo "error: $BUILD_DIR was configured with '$CACHED', not '$GENERATOR'." >&2
            echo "       Re-run with --clean to switch generator." >&2
            exit 1
        fi
        # Only the default disagreed, and the caller never asked for a
        # generator at all - keep what the tree has, and say why.
        echo "==> [$MODE] $BUILD_DIR already uses '$CACHED'; keeping it"
        echo "    (./build.sh $MODE ninja --clean to switch)"
        GENERATOR="$CACHED"
    fi
fi

CMAKE_ARGS+=(-G "$GENERATOR")

if [ "$CLEAN" = "1" ]; then
    echo "==> [$MODE] Cleaning $BUILD_DIR"
    rm -rf "$BUILD_DIR"
fi

echo "==> [$MODE] Configuring in $BUILD_DIR"
cmake -B "$BUILD_DIR" "${CMAKE_ARGS[@]}"

# Relative target on purpose: the symlink then survives the repository
# being moved or cloned to a different path.
ln -sf "$BUILD_DIR/compile_commands.json" compile_commands.json

echo "==> [$MODE] Building with $JOBS jobs"
cmake --build "$BUILD_DIR" -j"$JOBS"

if [ "$RUN_TESTS" = "1" ]; then
    echo "==> [$MODE] Testing"
    # The binary directly rather than ctest: ctest registers the whole
    # suite as ONE test, so a failure there tells you only that
    # something failed. This prints which case did.
    "./$BUILD_DIR/telemetry-tests"
fi

echo "==> [$MODE] Done: $BUILD_DIR/familiar-telemetry"
