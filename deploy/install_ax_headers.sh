#!/usr/bin/env bash
# Install AX Engine / AXCL headers into /soc.
# The runtime .so files (libax_engine.so, libax_sys.so, ...) are expected to
# already be in /soc/lib from the AX650 base image.
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
  SUDO=sudo
else
  SUDO=
fi

URL="https://raw.githubusercontent.com/Astra-Whale/SHtech_auto_aim_AX650-EnvCfg/for_2026_open_source/sources/axcl_inc.tar"

$SUDO mkdir -p /soc

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

if command -v curl >/dev/null 2>&1; then
  curl -L -o "$tmp/axcl_inc.tar" "$URL"
else
  wget -O "$tmp/axcl_inc.tar" "$URL"
fi

$SUDO tar -xvf "$tmp/axcl_inc.tar" -C /soc

echo "==> headers:"
ls -l /soc/include/ax_engine_api.h /soc/include/ax_sys_api.h

echo "==> runtime libs:"
ls -l /soc/lib/libax_engine.so* /soc/lib/libax_sys.so* 2>/dev/null || {
  echo "libax_engine/libax_sys not found in /soc/lib; locate them with:"
  echo "  find / -name 'libax_engine.so*' 2>/dev/null"
  echo "  find / -name 'libax_sys.so*' 2>/dev/null"
  exit 1
}
