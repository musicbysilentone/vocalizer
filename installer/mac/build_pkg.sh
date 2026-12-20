#!/bin/bash
# Builds VOCALIZER-<version>-macOS-Installer.pkg from the built (signed) VST3 bundle.
# usage: installer/mac/build_pkg.sh <path/to/VOCALIZER.vst3> <version> <output dir>
set -euo pipefail
VST3="$1"; VERSION="$2"; OUT="$3"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
ROOT="$WORK/root/Library/Audio/Plug-Ins/VST3"
mkdir -p "$ROOT" "$WORK/res"
ditto "$VST3" "$ROOT/VOCALIZER.vst3"

# the bundle must always go to /Library/Audio/Plug-Ins/VST3, never "relocated" to an old copy elsewhere
pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist"
# (pkgbuild may not list a .vst3 as a bundle at all - then there is nothing to relocate)
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$WORK/component.plist" > /dev/null 2>&1; do
  /usr/libexec/PlistBuddy -c "Delete :$i:BundleIsRelocatable" "$WORK/component.plist" > /dev/null 2>&1 || true
  /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$WORK/component.plist"
  i=$((i + 1))
done
pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" \
         --identifier com.silentone.vocalizer.vst3 --version "$VERSION" \
         --install-location / --scripts "$HERE/scripts" "$WORK/vocalizer-vst3.pkg"

for f in welcome.html conclusion.html; do sed "s/__VERSION__/$VERSION/g" "$HERE/resources/$f" > "$WORK/res/$f"; done
sed "s/__VERSION__/$VERSION/g" "$HERE/distribution.xml" > "$WORK/distribution.xml"
mkdir -p "$OUT"
productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/res" --package-path "$WORK" \
             "$OUT/VOCALIZER-$VERSION-macOS-Installer.pkg"

# sanity check: the payload has the plugin binary at the right place
pkgutil --payload-files "$WORK/vocalizer-vst3.pkg" | grep -q "Library/Audio/Plug-Ins/VST3/VOCALIZER.vst3/Contents/MacOS/VOCALIZER"
ls -la "$OUT"
