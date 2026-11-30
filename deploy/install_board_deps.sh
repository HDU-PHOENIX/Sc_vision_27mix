#!/usr/bin/env bash
# Install the build dependencies for the AX650/M4N board (Ubuntu 22.04 arm64).
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
  SUDO=sudo
else
  SUDO=
fi

$SUDO apt update
$SUDO apt install -y \
  build-essential cmake pkg-config \
  libopencv-dev libeigen3-dev libfmt-dev libspdlog-dev \
  libyaml-cpp-dev nlohmann-json3-dev libceres-dev libusb-1.0-0-dev

echo "==> OpenCV CMake config:"
find /usr -name OpenCVConfig.cmake 2>/dev/null | head -5

echo "==> if OpenCV is in a non-standard prefix, rerun cmake with:"
echo "    -DOpenCV_DIR=/path/to/opencv4"
