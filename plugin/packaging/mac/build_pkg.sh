#!/bin/bash
# Builds the Mac installer: one package per part, combined into a wizard with tick boxes.
# usage: build_pkg.sh VERSION ROOT OUTDIR   (ROOT holds Applications/ and Library/Audio/Plug-Ins/)
set -euo pipefail
V="$1"; ROOT="$2"; OUT="$3"; HERE="$(cd "$(dirname "$0")" && pwd)"
W="$(mktemp -d)"; mkdir -p "$W/pkgs" "$W/res" "$W/scripts" "$OUT"
cp "$HERE/postinstall" "$W/scripts/postinstall"
mkdir -p "$W/prescripts"; cp "$HERE/preinstall" "$W/prescripts/preinstall"; cp "$HERE/postinstall" "$W/prescripts/postinstall"
part() { # id  source  install-dir
  local id="$1" src="$2" dest="$3" r="$W/root-$1"
  mkdir -p "$r"; cp -R "$src" "$r/"
  pkgbuild --analyze --root "$r" "$W/$id.plist"
  local n=0
  while /usr/libexec/PlistBuddy -c "Print :$n" "$W/$id.plist" >/dev/null 2>&1; do
    /usr/libexec/PlistBuddy -c "Set :$n:BundleIsRelocatable false" "$W/$id.plist" 2>/dev/null || /usr/libexec/PlistBuddy -c "Add :$n:BundleIsRelocatable bool false" "$W/$id.plist"
    /usr/libexec/PlistBuddy -c "Delete :$n:BundleOverwriteAction" "$W/$id.plist" 2>/dev/null || true
    /usr/libexec/PlistBuddy -c "Add :$n:BundleOverwriteAction string upgrade" "$W/$id.plist"
    n=$((n+1))
  done
  local sc="$W/scripts"; [ "$id" = cleanup ] && sc="$W/prescripts"
  pkgbuild --root "$r" --component-plist "$W/$id.plist" --scripts "$sc" \
    --identifier "com.sameerpatwardhan.chordlens.$id" --version "$V" --install-location "$dest" "$W/pkgs/$id.pkg"
}
# 0. clean-up step: removes any earlier install first (no files, just the script)
mkdir -p "$W/root-cleanup"
pkgbuild --nopayload --scripts "$W/prescripts" --identifier com.sameerpatwardhan.chordlens.cleanup --version "$V" "$W/pkgs/cleanup.pkg"
# the uninstaller app
osacompile -o "$ROOT/Applications/ChordLens Uninstaller.app" "$HERE/uninstall.applescript"
ICON="$HERE/../../resources/icon.png"; mkdir -p "$W/u.iconset"
for s in 16 32 128 256 512; do
  sips -z $s $s "$ICON" --out "$W/u.iconset/icon_${s}x${s}.png" >/dev/null
  sips -z $((s*2)) $((s*2)) "$ICON" --out "$W/u.iconset/icon_${s}x${s}@2x.png" >/dev/null
done
iconutil -c icns "$W/u.iconset" -o "$ROOT/Applications/ChordLens Uninstaller.app/Contents/Resources/applet.icns" || true
codesign --force --deep --sign - "$ROOT/Applications/ChordLens Uninstaller.app"
part app    "$ROOT/Applications/ChordLens.app"                                  /Applications
part uninst "$ROOT/Applications/ChordLens Uninstaller.app"                      /Applications
part vst3   "$ROOT/Library/Audio/Plug-Ins/VST3/ChordLens.vst3"                  /Library/Audio/Plug-Ins/VST3
part au     "$ROOT/Library/Audio/Plug-Ins/Components/ChordLens.component"       /Library/Audio/Plug-Ins/Components
part aumidi "$ROOT/Library/Audio/Plug-Ins/Components/ChordLens MIDI.component"  /Library/Audio/Plug-Ins/Components
for f in welcome.html done.html; do sed "s/@V@/$V/g" "$HERE/$f" > "$W/res/$f"; done
sed "s/@V@/$V/g" "$HERE/distribution.xml" > "$W/distribution.xml"
productbuild --distribution "$W/distribution.xml" --resources "$W/res" --package-path "$W/pkgs" "$OUT/ChordLens-Installer-$V-Mac.pkg"
pkgutil --check-signature "$OUT/ChordLens-Installer-$V-Mac.pkg" || true
# a separate uninstaller to put next to the installer
mkdir -p "$OUT"; ditto -c -k --keepParent "$ROOT/Applications/ChordLens Uninstaller.app" "$OUT/ChordLens Uninstaller.zip"
pkgutil --payload-files "$OUT/ChordLens-Installer-$V-Mac.pkg" | grep -E "\.(app|vst3|component)$" || true
