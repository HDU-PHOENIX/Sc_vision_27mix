#!/usr/bin/env bash
# Run on the AX650 board (root) to create a cross-compile sysroot tarball.
#
# Usage:
#   bash make_board_sysroot.sh [output.tar.gz]
#
# Then copy the tarball to the x86 machine and extract it:
#   mkdir -p ~/ax650-sysroot
#   tar -xzf ax650-sysroot.tar.gz -C ~/ax650-sysroot
#
# Notes:
#   - The tarball can be large. Network scp is preferable to a FAT32 USB
#     stick because FAT32 has a 4 GB single-file limit.
#   - The board must have the build deps installed (libopencv-dev, fmt,
#     spdlog, yaml-cpp, nlohmann, Eigen, Ceres, libusb).
set -euo pipefail

OUT="${1:-/root/ax650-sysroot.tar.gz}"

paths=(
  usr/include
  usr/lib/aarch64-linux-gnu
  usr/share/cmake
  usr/share/eigen3
  usr/lib/cmake
  lib/aarch64-linux-gnu
  soc
)

existing=()
for p in "${paths[@]}"; do
  [ -e "/$p" ] && existing+=("$p")
done

if [ "${#existing[@]}" -eq 0 ]; then
  echo "nothing to pack" >&2
  exit 1
fi

echo "packing: ${existing[*]}"
tar -czhf "$OUT" -C / "${existing[@]}"

ls -lh "$OUT"
echo
echo "Copy to x86 and extract:"
echo "  scp $OUT <x86-user>@<x86-ip>:/tmp/"
echo "  mkdir -p ~/ax650-sysroot && tar -xzf /tmp/$(basename "$OUT") -C ~/ax650-sysroot"
echo
if [ "$(stat -c%s "$OUT")" -gt 4000000000 ]; then
  echo "WARNING: tarball is >4GB; a FAT32 USB stick cannot hold it. Use scp or exFAT." >&2
fi
