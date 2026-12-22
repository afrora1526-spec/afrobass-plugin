#!/usr/bin/env bash
set -euo pipefail

echo "=== AfroBass: Compilando plugin AU y VST3 para macOS ==="

ARCH="$(uname -m)"
if [ "$ARCH" = "arm64" ]; then
  TARGET_ARCH="arm64;x86_64"
else
  TARGET_ARCH="x86_64"
fi

cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="$TARGET_ARCH" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="10.13"

cmake --build build --config Release -j"$(sysctl -n hw.ncpu)"

AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU_DIR" "$VST3_DIR"

cp -R "build/AfroBass_artefacts/Release/AU/AfroBass.component" "$AU_DIR/"
cp -R "build/AfroBass_artefacts/Release/VST3/AfroBass.vst3" "$VST3_DIR/"

echo ""
echo "Listo. Plugins instalados en:"
echo "  AU:   $AU_DIR/AfroBass.component"
echo "  VST3: $VST3_DIR/AfroBass.vst3"
echo ""
echo "Abre Maschine -> Preferences -> Plug-ins -> Rescan."
