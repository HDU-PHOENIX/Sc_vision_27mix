#!/usr/bin/env bash
# 在 AX650 板子上运行 build_on_board.sh 生成的可执行文件。
#
# 用法：
#   bash deploy/run_on_board.sh standard_mpc_se configs/ax650.yaml
#   bash deploy/run_on_board.sh detector_video_test --config-path=configs/ax650.yaml --end-index=300 /path/armor.avi
#
# 可用环境变量：
#   BUILD_DIR 默认 build_ax650
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build_ax650}"

if [ "$#" -lt 1 ]; then
  echo "用法: bash deploy/run_on_board.sh <程序名> [参数...]" >&2
  echo "例如: bash deploy/run_on_board.sh standard_mpc_se configs/ax650.yaml" >&2
  exit 2
fi

PROGRAM="$1"
shift

BIN="$BUILD_DIR/$PROGRAM"
if [ ! -x "$BIN" ]; then
  echo "找不到可执行文件：$BIN" >&2
  echo "先运行：bash deploy/build_on_board.sh" >&2
  exit 1
fi

export LD_LIBRARY_PATH="/soc/lib:$ROOT/io/mindvision/lib/arm64:$ROOT/io/hikrobot/lib/arm64:${LD_LIBRARY_PATH:-}"
cd "$ROOT"
exec "$BIN" "$@"
