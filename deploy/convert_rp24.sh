#!/usr/bin/env bash
# Convert the rp24_0526 model to AX650 and install it into
# assets/rp24_0526.axmodel.
#
# The model is first made FP32 (Pulsar2 rejects the FP16 export), then the
# single [1,25200,22] output is split into keypoints/score/color/classes so
# the score gets its own quantization range, and the output head is kept FP32.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

PULSAR2="${PULSAR2:-$HOME/ax650/ax_pulsar2_8.0_package/bin/pulsar2}"
PYTHON="${PYTHON:-$HOME/ax650/ax_pulsar2_8.0_package/bin/python3}"

if [[ ! -x "$PULSAR2" ]]; then
  echo "pulsar2 not found at $PULSAR2 (set PULSAR2=/path/to/pulsar2)" >&2
  exit 1
fi

if [[ ! -f assets/rp24_0526_fp32.onnx || ! -f deploy/calib/sc_vision_calib.tar ]]; then
  echo "==> preparing FP32 ONNX and calibration set"
  "$PYTHON" deploy/prepare_rp24.py
fi

if [[ ! -f assets/rp24_0526_split.onnx ]]; then
  echo "==> splitting the 22-column output"
  "$PYTHON" deploy/split_rp24.py
fi

echo "==> converting rp24_0526 (split output, RGB input, FP32 head) to AX650"
"$PULSAR2" build \
  --target_hardware AX650 \
  --input assets/rp24_0526_split.onnx \
  --output_dir deploy/ax650/rp24 \
  --config deploy/pulsar2/rp24_ax650.json

cp deploy/ax650/rp24/compiled.axmodel assets/rp24_0526.axmodel
echo "==> installed assets/rp24_0526.axmodel"
echo "    input : uint8 (1,640,640,3) NHWC RGB"
echo "    outputs: keypoints [1,25200,8], score [1,25200,1],"
echo "             color [1,25200,4], classes [1,25200,9]"
