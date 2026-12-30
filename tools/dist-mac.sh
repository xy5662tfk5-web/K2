#!/usr/bin/env bash
# Build and package the Intel macOS AU, VST3 and Standalone versions.
set -euo pipefail
cd "$(dirname "$0")/.."
build=${BUILD:-build-dist-mac}
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release -DK2_BUILD_APP=ON \
  -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
cmake --build "$build" --parallel "$(sysctl -n hw.ncpu)" \
  --target K2000Reborn_AU K2000Reborn_VST3 K2000Reborn_Standalone
built="$build/app/K2000Reborn_artefacts/Release"
out="dist/K2000-Reborn-1.2.1-macOS-Intel"
rm -rf "$out"
mkdir -p "$out"
ditto "$built/AU/K2000 Reborn.component" "$out/K2000 Reborn.component"
ditto "$built/VST3/K2000 Reborn.vst3" "$out/K2000 Reborn.vst3"
ditto "$built/Standalone/K2000 Reborn.app" "$out/K2000 Reborn.app"
for bundle in "$out/K2000 Reborn.component" "$out/K2000 Reborn.vst3" "$out/K2000 Reborn.app"; do
  codesign --force --sign - "$bundle"
  codesign --verify --strict "$bundle"
done
cp README.md LICENSE CHANGELOG.md "$out/"
cp docs/guide.md docs/panel.png docs/macos-build.md "$out/"
ditto -c -k --norsrc --noextattr --keepParent "$out" "$out.zip"
echo "dist: $PWD/$out.zip"
