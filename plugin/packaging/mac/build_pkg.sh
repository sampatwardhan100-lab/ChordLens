#!/bin/bash
# Builds the Mac installer: one package per part, combined into a wizard with tick boxes.
# usage: build_pkg.sh VERSION ROOT OUTDIR   (ROOT holds Applications/ and Library/Audio/Plug-Ins/)
set -euo pipefail
V="$1"; ROOT="$2"; OUT="$3"; HERE="$(cd "$(dirname "$0")" && pwd)"
W="$(mktemp -d)"; mkdir -p "$W/pkgs" "$W/res" "$W/scripts" "$OUT"
cp "$HERE/postinstall" "$W/scripts/postinstall"
part() { # id  source  install-dir
  local id="$1" src="$2" dest="$3" r="$W/root-$1"
  mkdir -p "$r"; cp -R "$src" "$r/"
  pkgbuild --analyze --root "$r" "$W/$id.plist"
  /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$W/$id.plist" 2>/dev/null || true
  pkgbuild --root "$r" --component-plist "$W/$id.plist" --scripts "$W/scripts" \
    --identifier "com.sameerpatwardhan.chordlens.$id" --version "$V" --install-location "$dest" "$W/pkgs/$id.pkg"
}
part app    "$ROOT/Applications/ChordLens.app"                                  /Applications
part vst3   "$ROOT/Library/Audio/Plug-Ins/VST3/ChordLens.vst3"                  /Library/Audio/Plug-Ins/VST3
part au     "$ROOT/Library/Audio/Plug-Ins/Components/ChordLens.component"       /Library/Audio/Plug-Ins/Components
part aumidi "$ROOT/Library/Audio/Plug-Ins/Components/ChordLens MIDI.component"  /Library/Audio/Plug-Ins/Components
for f in welcome.html done.html; do sed "s/@V@/$V/g" "$HERE/$f" > "$W/res/$f"; done
sed "s/@V@/$V/g" "$HERE/distribution.xml" > "$W/distribution.xml"
productbuild --distribution "$W/distribution.xml" --resources "$W/res" --package-path "$W/pkgs" "$OUT/ChordLens-Installer-$V-Mac.pkg"
pkgutil --check-signature "$OUT/ChordLens-Installer-$V-Mac.pkg" || true
pkgutil --payload-files "$OUT/ChordLens-Installer-$V-Mac.pkg" | grep -E "\.(app|vst3|component)$" || true
