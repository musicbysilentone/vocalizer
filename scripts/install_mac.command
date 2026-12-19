#!/bin/bash
# VOCALIZER installer for macOS - double-click in Finder (first time: right-click > Open).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"

echo "Installing VOCALIZER.vst3 -> $VST3_DIR"
mkdir -p "$VST3_DIR"
rm -rf "$VST3_DIR/VOCALIZER.vst3"
cp -R "$HERE/VOCALIZER.vst3" "$VST3_DIR/"
# The build is ad-hoc signed, not notarized: remove the download quarantine so the DAW can load it.
xattr -dr com.apple.quarantine "$VST3_DIR/VOCALIZER.vst3" 2>/dev/null || true

echo ""
echo "Done. Start your DAW and rescan plugins."
echo "Hotovo. Spustte DAW a znovu prohledejte pluginy."
