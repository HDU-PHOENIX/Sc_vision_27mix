#!/usr/bin/env python3
"""Prepare the rp24_0526 model for Pulsar2 + build the calibration set.

Run with the Python bundled with Pulsar2 (it has onnx, numpy, cv2):

    ~/ax650/ax_pulsar2_8.0_package/bin/python3 deploy/prepare_rp24.py

It does two things:
  1. assets/rp24_0526.onnx is an FP16 export, which the Pulsar2 quantizer
     rejects. Convert every FP16 tensor to FP32 and write
     assets/rp24_0526_fp32.onnx.
  2. Extract 64 frames from assets/demo/demo.avi into deploy/calib/images and
     pack them into deploy/calib/sc_vision_calib.tar.
"""

from __future__ import annotations

import os
import shutil
import sys
import tarfile

import cv2
import numpy as np
import onnx
from onnx import TensorProto, numpy_helper

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_ONNX = os.path.join(ROOT, "assets", "rp24_0526.onnx")
DST_ONNX = os.path.join(ROOT, "assets", "rp24_0526_fp32.onnx")
VIDEO = os.path.join(ROOT, "assets", "demo", "demo.avi")
CALIB_DIR = os.path.join(ROOT, "deploy", "calib", "images")
CALIB_TAR = os.path.join(ROOT, "deploy", "calib", "sc_vision_calib.tar")


def convert_fp16_to_fp32() -> None:
    if os.path.exists(DST_ONNX):
        print(f"[onnx] {DST_ONNX} already exists, skipping")
        return

    model = onnx.load(SRC_ONNX)
    converted = 0
    initializers = []
    for tensor in model.graph.initializer:
        if tensor.data_type == TensorProto.FLOAT16:
            array = numpy_helper.to_array(tensor).astype(np.float32)
            initializers.append(numpy_helper.from_array(array, tensor.name))
            converted += 1
        else:
            initializers.append(tensor)

    model.graph.ClearField("initializer")
    model.graph.initializer.extend(initializers)

    for value_info in (
        list(model.graph.input) + list(model.graph.output) + list(model.graph.value_info)
    ):
        tensor_type = value_info.type.tensor_type
        if tensor_type.elem_type == TensorProto.FLOAT16:
            tensor_type.elem_type = TensorProto.FLOAT

    for node in model.graph.node:
        if node.op_type == "Cast":
            for attribute in node.attribute:
                if attribute.name == "to" and attribute.i == TensorProto.FLOAT16:
                    attribute.i = TensorProto.FLOAT

    onnx.checker.check_model(model)
    onnx.save(model, DST_ONNX)
    print(f"[onnx] converted {converted} FP16 initializers -> {DST_ONNX}")


def build_calibration() -> None:
    if os.path.exists(CALIB_TAR):
        print(f"[calib] {CALIB_TAR} already exists, skipping")
        return

    if os.path.isdir(CALIB_DIR):
        shutil.rmtree(CALIB_DIR)
    os.makedirs(CALIB_DIR, exist_ok=True)

    capture = cv2.VideoCapture(VIDEO)
    if not capture.isOpened():
        raise SystemExit(f"cannot open {VIDEO}")

    frame_count = int(capture.get(cv2.CAP_PROP_FRAME_COUNT))
    saved = 0
    for index in range(64):
        if frame_count > 0:
            capture.set(cv2.CAP_PROP_POS_FRAMES, index * frame_count // 64)
        ok, frame = capture.read()
        if not ok:
            break
        cv2.imwrite(os.path.join(CALIB_DIR, f"{index:04d}.jpg"), frame)
        saved += 1
    capture.release()

    if saved == 0:
        raise SystemExit("no calibration frames extracted")

    with tarfile.open(CALIB_TAR, "w") as tar:
        for name in sorted(os.listdir(CALIB_DIR)):
            tar.add(os.path.join(CALIB_DIR, name), arcname=name)
    print(f"[calib] extracted {saved} frames -> {CALIB_TAR}")


def main() -> int:
    convert_fp16_to_fp32()
    build_calibration()
    print("[done] now run: deploy/convert_rp24.sh")
    return 0


if __name__ == "__main__":
    sys.exit(main())
