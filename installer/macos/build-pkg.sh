#!/bin/bash
# Builds Briiz-Installer.pkg from the built plugin bundles.
# Usage: installer/macos/build-pkg.sh <artefacts dir> <version> <output.pkg>
#   <artefacts dir> is build/Briiz_artefacts/Release (holds AU/, VST3/, Standalone/)
set -euo pipefail

ART="$1"; VERSION="$2"; OUT="$3"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

stage() { # name source-bundle
  mkdir -p "$WORK/root-$1"
  ditto "$2" "$WORK/root-$1/$(basename "$2")"
  # Never relocate onto some other copy of the bundle the user may have elsewhere.
  pkgbuild --analyze --root "$WORK/root-$1" "$WORK/$1.plist"
  plutil -replace 0.BundleIsRelocatable -bool NO "$WORK/$1.plist"
}

stage au   "$ART/AU/Briiz.component"
stage vst3 "$ART/VST3/Briiz.vst3"
stage app  "$ART/Standalone/Briiz.app"

pkgbuild --root "$WORK/root-au" --component-plist "$WORK/au.plist" \
  --identifier dk.briiz.synth.au --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/Components" \
  --scripts "$HERE/scripts" "$WORK/briiz-au.pkg"
pkgbuild --root "$WORK/root-vst3" --component-plist "$WORK/vst3.plist" \
  --identifier dk.briiz.synth.vst3 --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/VST3" "$WORK/briiz-vst3.pkg"
pkgbuild --root "$WORK/root-app" --component-plist "$WORK/app.plist" \
  --identifier dk.briiz.synth.app --version "$VERSION" \
  --install-location "/Applications" "$WORK/briiz-app.pkg"

sed "s/@VERSION@/$VERSION/g" "$HERE/distribution.xml" > "$WORK/distribution.xml"
productbuild --distribution "$WORK/distribution.xml" --resources "$HERE/resources" \
  --package-path "$WORK" "$OUT"
echo "Built $OUT"
