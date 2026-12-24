#!/bin/bash
# VOCALIZER - build the macOS release on your own Mac (when GitHub has no Mac machines free).
#
#   curl -fsSL https://raw.githubusercontent.com/musicbysilentone/vocalizer/main/scripts/build_mac_release.sh | bash
#
# Result on your Desktop: VOCALIZER-<version>-macOS-Installer.pkg and VOCALIZER-<version>-macOS-VST3.zip
# (universal: Apple Silicon + Intel). Nothing is installed except, if missing, Apple's command line tools
# and CMake (into your user Python). Takes about 5-15 minutes.
set -euo pipefail

WORK="$HOME/vocalizer-build"
OUTDIR="$HOME/Desktop"

say() { printf '\n\033[1m== %s\033[0m\n' "$1"; }

say "1/6 Checking tools"
if ! xcode-select -p > /dev/null 2>&1; then
    echo "Apple command line tools are missing - a window will ask to install them."
    echo "Install them, then run this command again."
    xcode-select --install || true
    exit 1
fi
if ! command -v cmake > /dev/null 2>&1; then
    echo "CMake not found - installing it into your user Python (pip)..."
    python3 -m pip install --user --quiet cmake
    export PATH="$(python3 -m site --user-base)/bin:$PATH"
fi
cmake --version | head -1

say "2/6 Downloading the source"
if [ -d "$WORK/.git" ]; then
    git -C "$WORK" fetch --quiet origin main && git -C "$WORK" reset --quiet --hard origin/main
else
    rm -rf "$WORK"
    git clone --quiet https://github.com/musicbysilentone/vocalizer.git "$WORK"
fi
cd "$WORK"
VERSION=$(sed -nE 's/^project\(VOCALIZER VERSION ([0-9.]+).*/\1/p' CMakeLists.txt)
echo "VOCALIZER $VERSION"

say "3/6 Building (universal Apple Silicon + Intel)"
cmake -B build -DCMAKE_BUILD_TYPE=Release > build-configure.log 2>&1 || { tail -30 build-configure.log; exit 1; }
cmake --build build --config Release --target VOCALIZER_VST3 --parallel "$(sysctl -n hw.ncpu)" > build.log 2>&1 || { tail -40 build.log; exit 1; }
PLUG=build/VOCALIZER_artefacts/Release/VST3/VOCALIZER.vst3
lipo -info "$PLUG/Contents/MacOS/VOCALIZER"

say "4/6 Signing (ad-hoc)"
codesign --force --deep --sign - "$PLUG"

say "5/6 Packaging"
rm -rf dist && mkdir -p dist/VOCALIZER
cp -R "$PLUG" dist/VOCALIZER/
cp scripts/INSTALL.txt docs/MANUAL_CS.md docs/MANUAL_EN.md scripts/install_mac.command dist/VOCALIZER/
chmod +x dist/VOCALIZER/install_mac.command
(cd dist && ditto -c -k --keepParent VOCALIZER "VOCALIZER-${VERSION}-macOS-VST3.zip")
bash installer/mac/build_pkg.sh "$PLUG" "$VERSION" dist

say "6/6 Copying to your Desktop"
cp dist/*.pkg dist/*.zip "$OUTDIR/"
ls -la "$OUTDIR"/VOCALIZER-"$VERSION"-macOS-*
echo
echo "Done. Send the two files above to Claude (drag them into the chat) and they will be added to the GitHub release."
echo "Hotovo. Ty dva soubory pošlete Claudovi do chatu a přidá je k vydání na GitHubu."
