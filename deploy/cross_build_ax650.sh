#!/usr/bin/env bash
# Cross-compile Sc_vision + buff_video_test for AX650 on x86.
#
# Prerequisites:
#   1. ARM GNU 9.2 aarch64 toolchain (this script downloads it if missing)
#   2. A target sysroot copied from the board:
#        bash deploy/make_board_sysroot.sh /root/ax650-sysroot.tar.gz   # on board
#        scp root@<board>:/root/ax650-sysroot.tar.gz /tmp/               # on x86
#        mkdir -p ~/ax650-sysroot
#        tar -xzf /tmp/ax650-sysroot.tar.gz -C ~/ax650-sysroot
#
# Usage:
#   bash deploy/cross_build_ax650.sh
#
# Environment overrides:
#   AX650_TOOLCHAIN_ROOT  default: $HOME/toolchains/gcc-arm-9.2-...
#   AX650_SYSROOT         default: $HOME/ax650-sysroot
#   BUFF_ROOT             default: $HOME/code/buff_video_test
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

TOOLCHAIN_NAME="gcc-arm-9.2-2019.12-x86_64-aarch64-none-linux-gnu"
TOOLCHAIN_ROOT="${AX650_TOOLCHAIN_ROOT:-$HOME/toolchains/$TOOLCHAIN_NAME}"
TOOLCHAIN_URL="https://developer.arm.com/-/media/Files/downloads/gnu-a/9.2-2019.12/binrel/${TOOLCHAIN_NAME}.tar.xz"
SYSROOT="${AX650_SYSROOT:-$HOME/ax650-sysroot}"
BUFF_ROOT="${BUFF_ROOT:-$HOME/code/buff_video_test}"

BUILD_DIR="$ROOT/build_ax650_cross"
BUFF_BUILD="$BUFF_ROOT/build_ax650_cross"
PACKAGE="$ROOT/build/ax650"

log() { echo -e "\033[1;32m[AX650-cross]\033[0m $*"; }
die() { echo -e "\033[1;31m[AX650-cross]\033[0m $*" >&2; exit 1; }

prepare_toolchain() {
  if [ -x "$TOOLCHAIN_ROOT/bin/aarch64-none-linux-gnu-g++" ]; then
    log "toolchain ready: $TOOLCHAIN_ROOT"
    return 0
  fi

  local parent
  parent="$(dirname "$TOOLCHAIN_ROOT")"
  mkdir -p "$parent"
  local tarball="$parent/$TOOLCHAIN_NAME.tar.xz"
  if [ ! -f "$tarball" ] || ! xz -t "$tarball" >/dev/null 2>&1; then
    rm -f "$tarball"
    log "downloading toolchain: $TOOLCHAIN_URL"
    if command -v curl >/dev/null 2>&1; then
      curl -L --retry 3 --max-time 1800 -o "$tarball" "$TOOLCHAIN_URL"
    else
      wget -O "$tarball" "$TOOLCHAIN_URL"
    fi
    xz -t "$tarball" >/dev/null 2>&1 || die "toolchain tarball is corrupt: $tarball"
  fi
  log "extracting toolchain"
  tar -xf "$tarball" -C "$parent"
  [ -x "$TOOLCHAIN_ROOT/bin/aarch64-none-linux-gnu-g++" ] || die "toolchain layout is wrong"
}

check_sysroot() {
  [ -d "$SYSROOT" ] || die "sysroot not found: $SYSROOT"
  if ! find "$SYSROOT" -name OpenCVConfig.cmake -print -quit 2>/dev/null | grep -q .; then
    die "OpenCVConfig.cmake not found in $SYSROOT (is the board sysroot complete?)"
  fi
  [ -f "$SYSROOT/soc/include/ax_engine_api.h" ] || die "missing $SYSROOT/soc/include/ax_engine_api.h"
  [ -f "$SYSROOT/soc/lib/libax_engine.so" ] || die "missing $SYSROOT/soc/lib/libax_engine.so"
  [ -f "$SYSROOT/soc/lib/libax_sys.so" ] || die "missing $SYSROOT/soc/lib/libax_sys.so"
  log "sysroot ready: $SYSROOT"
}

prepare_toolchain
check_sysroot

export AX650_TOOLCHAIN_ROOT="$TOOLCHAIN_ROOT"
export AX650_SYSROOT="$SYSROOT"

GEN=()
if command -v ninja >/dev/null 2>&1; then
  GEN=(-G Ninja)
fi

log "configuring Sc_vision"
cmake -S "$ROOT" -B "$BUILD_DIR" "${GEN[@]}" \
  -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/aarch64-toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DUSE_OPENVINO=OFF \
  -DUSE_AX_ENGINE=ON \
  -DAX_RUNTIME_ROOT="$SYSROOT/soc" \
  -DBUILD_TESTS=ON

log "building standard / standard_mpc_se"
cmake --build "$BUILD_DIR" --parallel "$(nproc)" --target standard standard_mpc_se

log "building offline tests (optional targets)"
for target in detector_video_test camera_test auto_buff_test; do
  if ! cmake --build "$BUILD_DIR" --parallel "$(nproc)" --target "$target"; then
    echo "WARN: $target failed; continuing" >&2
  fi
done

if [ -d "$BUFF_ROOT" ]; then
  log "configuring/building buff_video_test"
  cmake -S "$BUFF_ROOT" -B "$BUFF_BUILD" "${GEN[@]}" \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/aarch64-toolchain.cmake" \
    -DAX_INCLUDE_DIR="$SYSROOT/soc/include" \
    -DAX_ENGINE_LIBRARY="$SYSROOT/soc/lib/libax_engine.so" \
    -DAX_SYS_LIBRARY="$SYSROOT/soc/lib/libax_sys.so"
  cmake --build "$BUFF_BUILD" --parallel "$(nproc)"
else
  echo "WARN: BUFF_ROOT not found: $BUFF_ROOT" >&2
fi

log "packaging"
rm -rf "$PACKAGE"
mkdir -p "$PACKAGE/bin" "$PACKAGE/lib" "$PACKAGE/configs" "$PACKAGE/assets"

for f in standard standard_mpc_se detector_video_test camera_test auto_buff_test; do
  [ -x "$BUILD_DIR/$f" ] && cp "$BUILD_DIR/$f" "$PACKAGE/bin/"
done
[ -x "$BUFF_BUILD/buff_video_test" ] && cp "$BUFF_BUILD/buff_video_test" "$PACKAGE/bin/"

cp "$ROOT/configs/ax650.yaml" "$PACKAGE/configs/"
cp "$ROOT/assets/rp24_0526.axmodel" "$PACKAGE/assets/"
cp "$ROOT/assets/tiny_resnet.onnx" "$PACKAGE/assets/"
cp "$ROOT/io/mindvision/lib/arm64/libMVSDK.so" "$PACKAGE/lib/"
cp "$ROOT/io/hikrobot/lib/arm64/libMvCameraControl.so" "$PACKAGE/lib/"

cat > "$PACKAGE/run.sh" <<'EOF'
#!/usr/bin/env bash
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
export LD_LIBRARY_PATH="/soc/lib:$HERE/lib:${LD_LIBRARY_PATH:-}"
cd "$HERE"
exec "$HERE/bin/${1:-standard}" "${@:2}"
EOF
chmod +x "$PACKAGE/run.sh"

cat > "$PACKAGE/README.txt" <<'EOF'
AX650 cross-compiled package
============================

Run from this directory (run.sh sets LD_LIBRARY_PATH and cwd):

  ./run.sh standard configs/ax650.yaml
  ./run.sh standard_mpc_se configs/ax650.yaml

Offline tests:

  ./run.sh detector_video_test --config-path=configs/ax650.yaml --end-index=300 /path/video.avi
  ./run.sh camera_test --config-path=configs/ax650.yaml
  ./run.sh buff_video_test --model=/path/buff.axmodel --video=/path/buff.avi --display

Notes:
  - lib/ contains the MindVision/Hikrobot camera SDKs.
  - /soc/lib must contain libax_engine.so and libax_sys.so.
  - auto_buff_test uses the current AX buff stub; it will not detect targets.
EOF

TARBALL="$ROOT/build/ax650_binaries_$(date +%Y%m%d).tar.gz"
tar -czf "$TARBALL" -C "$PACKAGE" .
log "done"
ls -lh "$TARBALL"
file "$PACKAGE/bin/standard" "$PACKAGE/bin/buff_video_test" 2>/dev/null || true
