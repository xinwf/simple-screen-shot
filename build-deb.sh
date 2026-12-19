#!/usr/bin/env bash
# Build the Debian (.deb) package for SimpleScreenShot via CMake/CPack.
#
# Usage:
#   ./build-deb.sh                    incremental build + package into build-deb/
#   ./build-deb.sh --clean            wipe build-deb/ first, then full rebuild + package
#   ./build-deb.sh --distro ubuntu26.04
#                                     tag the package with the build baseline,
#                                     e.g. simplescreenshot_1.0.7-2ubuntu26.04_amd64.deb
#                                     (Ubuntu 24.10+ renamed several runtime
#                                     libraries to *t64, so the 20.04-built
#                                     package cannot be installed there)
#
# The development build directory (build/) is not touched; packaging uses
# its own build-deb/ directory.
set -euo pipefail

cd "$(dirname "$(readlink -f "$0")")"

BUILD_DIR=build-deb
CLEAN=0
DISTRO=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --clean) CLEAN=1 ;;
        --distro) DISTRO="${2:-}"; shift ;;
        --distro=*) DISTRO="${1#*=}" ;;
        *)
            echo "未知参数: $1 (支持: --clean, --distro <tag>)" >&2
            exit 2
            ;;
    esac
    shift
done

if [[ "$CLEAN" == 1 ]]; then
    rm -rf "$BUILD_DIR"
    echo "==> 已清除 $BUILD_DIR/"
fi

for dep in cmake dpkg-shlibdeps pkg-config file; do
    if ! command -v "$dep" >/dev/null 2>&1; then
        echo "==> 缺少构建依赖: $dep" >&2
        echo "    Ubuntu/Debian 可执行:" >&2
        echo "    sudo apt install build-essential cmake pkg-config dpkg-dev file \\" >&2
        echo "        libgtk-3-dev libcairo2-dev libpango1.0-dev libfontconfig1-dev \\" >&2
        echo "        libx11-dev libxext-dev libxtst-dev libxfixes-dev libglib2.0-dev" >&2
        exit 1
    fi
done

echo "==> 配置 CMake (Release${DISTRO:+, 包标记 $DISTRO})"
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DSC_PACKAGE_DISTRO="$DISTRO"

echo "==> 编译 ($(nproc) 并行)"
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "==> 生成 deb 包"
rm -f "$BUILD_DIR"/simplescreenshot_*.deb
(cd "$BUILD_DIR" && cpack -G DEB)

DEBS=( "$BUILD_DIR"/simplescreenshot_*.deb )
DEB="${DEBS[${#DEBS[@]}-1]}"
echo "==> 完成: $DEB ($(du -h "$DEB" | cut -f1))"

if command -v lintian >/dev/null 2>&1; then
    echo "==> lintian 质检"
    lintian "$DEB" && echo "==> lintian 通过,无问题" || true
fi
