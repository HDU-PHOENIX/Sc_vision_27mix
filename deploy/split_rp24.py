#!/usr/bin/env python3
"""Split the rp24 single output [1,25200,22] into four tensors.

Why: the 22 columns mix box/keypoint coordinates (range ~0..640) with the
objectness logit (range ~-10..10). Pulsar2 quantizes a tensor with one scale,
so the large coordinate range crushes the score to 0. Giving the score its own
graph output lets it use its own scale.

Output order (must match tasks/auto_aim/yolos/yolov5.cpp):
    keypoints [1,25200,8]   cols 0..7
    score     [1,25200,1]   col  8
    color     [1,25200,4]   cols 9..12
    classes   [1,25200,9]   cols 13..21

Run with the Python bundled with Pulsar2:

    ~/ax650/ax_pulsar2_8.0_package/bin/python3 deploy/split_rp24.py
"""

from __future__ import annotations

import os
import sys

import numpy as np
import onnx
import onnxruntime as ort
from onnx import TensorProto, helper

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets", "rp24_0526_fp32.onnx")
DST = os.path.join(ROOT, "assets", "rp24_0526_split.onnx")

SPLITS = [
    ("out_keypoints", 8),
    ("out_score", 1),
    ("out_color", 4),
    ("out_classes", 9),
]


def main() -> int:
    model = onnx.load(SRC)
    if len(model.graph.output) != 1:
        raise SystemExit(f"expected one graph output, got {len(model.graph.output)}")

    source_name = model.graph.output[0].name
    del model.graph.output[:]

    node = helper.make_node(
        "Split",
        inputs=[source_name],
        outputs=[name for name, _ in SPLITS],
        axis=2,
        split=[size for _, size in SPLITS],
        name="sc_vision_output_split",
    )
    model.graph.node.append(node)

    for name, size in SPLITS:
        model.graph.output.append(
            helper.make_tensor_value_info(name, TensorProto.FLOAT, [1, 25200, size])
        )

    onnx.checker.check_model(model)
    onnx.save(model, DST)
    print(f"[split] wrote {DST}")

    session = ort.InferenceSession(DST, providers=["CPUExecutionProvider"])
    dummy = np.zeros((1, 3, 640, 640), dtype=np.float32)
    outputs = session.run(None, {session.get_inputs()[0].name: dummy})
    print("[split] ORT outputs:", [o.shape for o in outputs])
    return 0


if __name__ == "__main__":
    sys.exit(main())
