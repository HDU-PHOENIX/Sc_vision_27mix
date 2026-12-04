#!/usr/bin/env bash
# 在 AX650/M4N 板子上原生编译自瞄主程序和离线视频测试。
#
# 用法：
#   bash deploy/build_on_board.sh              # 主程序 + 视频测试
#   bash deploy/build_on_board.sh --formal     # 只编上车主程序
#
# 可用环境变量：
#   BUILD_DIR       默认 build_ax650
#   JOBS            默认 nproc
#   AX_RUNTIME_ROOT 默认 /soc
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build_ax650}"
JOBS="${JOBS:-$(nproc)}"
AX_RUNTIME_ROOT="${AX_RUNTIME_ROOT:-/soc}"

if [ "${1:-}" = "--formal" ]; then
  TARGETS=(standard_mpc_se)
else
  TARGETS=(standard_mpc_se detector_video_test)
fi

log() { echo -e "\033[1;32m[AX650]\033[0m $*"; }
die() { echo -e "\033[1;31m[AX650]\033[0m $*" >&2; exit 1; }

[ -f "$AX_RUNTIME_ROOT/include/ax_engine_api.h" ] ||
  die "缺少 $AX_RUNTIME_ROOT/include/ax_engine_api.h，先在板子上运行：sudo bash deploy/install_ax_headers.sh"

for lib in libax_engine.so libax_sys.so; do
  if [ ! -e "$AX_RUNTIME_ROOT/lib/$lib" ]; then
    echo "warning: 没找到 $AX_RUNTIME_ROOT/lib/$lib" >&2
    echo "         用下面的命令定位后，通过 -DAX_ENGINE_LIBRARY/-DAX_SYS_LIBRARY 指定：" >&2
    echo "         find / -name '$lib*' 2>/dev/null" >&2
  fi
done

log "配置：$BUILD_DIR"
cmake -S "$ROOT" -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE=Release \
  -DUSE_OPENVINO=OFF \
  -DUSE_AX_ENGINE=ON \
  -DAX_RUNTIME_ROOT="$AX_RUNTIME_ROOT" \
  -DBUILD_TESTS=ON

log "编译：${TARGETS[*]}（并行 $JOBS）"
cmake --build "$BUILD_DIR" --parallel "$JOBS" --target "${TARGETS[@]}"

for target in "${TARGETS[@]}"; do
  [ -x "$BUILD_DIR/$target" ] || die "没有生成 $BUILD_DIR/$target"
done

cat <<EOF

================ 编译完成 ================
二进制：
  $BUILD_DIR/standard_mpc_se        # 上车的正式自瞄
  $BUILD_DIR/detector_video_test    # 离线视频识别测试

运行（会自动设置 LD_LIBRARY_PATH 并 cd 到仓库根目录）：
  bash deploy/run_on_board.sh standard_mpc_se configs/ax650.yaml
  bash deploy/run_on_board.sh detector_video_test --config-path=configs/ax650.yaml --end-index=300 /path/to/armor.avi

如果直接运行二进制，需要：
  export LD_LIBRARY_PATH=/soc/lib:\$PWD/io/mindvision/lib/arm64:\$PWD/io/hikrobot/lib/arm64:\$LD_LIBRARY_PATH
  ./$BUILD_DIR/standard_mpc_se configs/ax650.yaml
EOF
