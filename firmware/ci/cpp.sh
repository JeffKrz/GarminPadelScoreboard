export TERM=${TERM:="xterm-256color"}


PICO_SDK_VERSION="2.1.1"
PIMORONI_PICO_VERSION="feature/picovector2-and-layers"


function log_success {
	echo -e "$(tput setaf 2)$1$(tput sgr0)"
}

function log_inform {
	echo -e "$(tput setaf 6)$1$(tput sgr0)"
}

function log_warning {
	echo -e "$(tput setaf 1)$1$(tput sgr0)"
}

function ci_clone {
    NAME=$1
    USER=$2
    REPO=$3
    BRANCH=$4
    REPO_PATH="$CI_BUILD_ROOT/$REPO"
    log_inform "Preparing $NAME $USER/$REPO/$BRANCH"

    if git -C "$REPO_PATH" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        log_inform "$NAME already exists; reusing it"
    elif [ -e "$REPO_PATH" ]; then
        log_warning "$REPO_PATH exists but is not a Git repository"
        return 1
    else
        git clone "https://github.com/$USER/$REPO" "$REPO_PATH" || return 1
    fi

    git -C "$REPO_PATH" checkout "$BRANCH" || return 1
    git -C "$REPO_PATH" submodule update --init || return 1
}

function ci_install_build_deps {
    if command -v dnf >/dev/null 2>&1; then
        sudo dnf install ccache cmake make gcc gcc-c++ git \
            arm-none-eabi-gcc-cs arm-none-eabi-gcc-cs-c++ \
            arm-none-eabi-binutils-cs arm-none-eabi-newlib
    elif command -v apt-get >/dev/null 2>&1; then
        sudo apt-get update && sudo apt-get install ccache cmake make build-essential \
            gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib
    else
        log_warning "Unsupported package manager; install CMake, Make, ccache, and the arm-none-eabi toolchain manually"
        return 1
    fi
}

function ci_apt_install_build_deps {
    ci_install_build_deps "$@"
}

function ci_prepare_all {
    mkdir -p "$CI_BUILD_ROOT" || return 1
    ci_clone "Pimoroni Pico" "pimoroni" "pimoroni-pico" "$PIMORONI_PICO_VERSION" || return 1
    ci_clone "Pico SDK" "raspberrypi" "pico-sdk" "$PICO_SDK_VERSION" || return 1
    if [ "$PICO_SDK_VERSION" = "2.1.1" ]; then
        # SDK 2.1.1 relies on an implicit uint8_t include that GCC 16 rejects.
        local PIO_HEADER_NAME PIO_HEADER
        for PIO_HEADER_NAME in pio_types.h output_format.h; do
            PIO_HEADER="$CI_BUILD_ROOT/pico-sdk/tools/pioasm/$PIO_HEADER_NAME"
            if [ ! -f "$PIO_HEADER" ]; then
                log_warning "Pico SDK pioasm header not found: $PIO_HEADER"
                return 1
            fi
            if ! grep -q '^#include <cstdint>$' "$PIO_HEADER"; then
                sed -i '/^#define _.*_H$/a #include <cstdint>' "$PIO_HEADER" || return 1
            fi
        done
    fi
}

function ci_debug {
    log_inform "Project root: $CI_PROJECT_ROOT"
    log_inform "Build root: $CI_BUILD_ROOT"
}

function ci_cmake_configure {
    PIMORONI_PICO_PATH="$CI_BUILD_ROOT/pimoroni-pico"
    PICO_SDK_PATH="$CI_BUILD_ROOT/pico-sdk"
    CMAKE_INSTALL_PREFIX="$CI_BUILD_ROOT/out"
    TOOLS_DIR="$CI_BUILD_ROOT/tools"

    cmake -S "$CI_PROJECT_ROOT" -B "$CI_BUILD_ROOT" \
    -DPICOTOOL_FORCE_FETCH_FROM_GIT=1 \
    -DPICOTOOL_FETCH_FROM_GIT_PATH="$TOOLS_DIR/picotool" \
    -DPICO_BUILD_DOCS=0 \
    -DCMAKE_BUILD_TYPE="$CI_BUILD_TYPE" \
    -DCMAKE_INSTALL_PREFIX="$CMAKE_INSTALL_PREFIX" \
    -DPIMORONI_PICO_PATH="$PIMORONI_PICO_PATH" \
    -DPICO_SDK_PATH="$PICO_SDK_PATH" \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
}

function ci_cmake_build {
    ccache --zero-stats || true
    local build_status=0
    cmake --build "$CI_BUILD_ROOT" -j 2 || build_status=$?
    ccache --show-stats || true
    return "$build_status"
}

function ci_cmake_package {
    cmake --build "$CI_BUILD_ROOT" --target package -j 2
}

if [ "${CI_USE_ENV:-}" != "1" ]; then
    SCRIPT_PATH="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
    CI_PROJECT_ROOT="$(realpath "$SCRIPT_PATH/..")"
    CI_BUILD_ROOT="$(pwd)"
fi

if [ -z ${CI_BUILD_TYPE+x} ]; then
    CI_BUILD_TYPE="Release"
fi

ci_debug