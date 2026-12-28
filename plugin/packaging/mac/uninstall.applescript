-- ChordLens Uninstaller: removes the ChordLens app and plug-ins (VST3, AU, AU MIDI FX)
set theItems to "• ChordLens app (Applications)" & return & "• ChordLens VST3 plug-in" & return & "• ChordLens AU and AU MIDI FX plug-ins"
set r to display dialog "Remove ChordLens from this Mac?" & return & return & theItems with title "ChordLens Uninstaller" buttons {"Cancel", "Remove ChordLens"} default button "Remove ChordLens" cancel button "Cancel" with icon caution
set keepSettings to button returned of (display dialog "Also remove your ChordLens settings and saved layouts?" & return & "(Chords saved inside your DAW projects are not affected.)" with title "ChordLens Uninstaller" buttons {"Keep settings", "Remove settings"} default button "Keep settings")
set homeDir to POSIX path of (path to home folder)
set cmd to "for base in /Library/Audio/Plug-Ins " & quoted form of (homeDir & "Library/Audio/Plug-Ins") & "; do rm -rf \"$base/VST3/ChordLens.vst3\" \"$base/Components/ChordLens.component\" \"$base/Components/ChordLens MIDI.component\"; done; " & ¬
  "for app in /Applications/ChordLens.app " & quoted form of (homeDir & "Applications/ChordLens.app") & "; do if [ -d \"$app\" ] && /usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' \"$app/Contents/Info.plist\" 2>/dev/null | grep -q '^com.sameerpatwardhan.chordlens'; then rm -rf \"$app\"; fi; done; " & ¬
  "for id in $(pkgutil --pkgs | grep '^com.sameerpatwardhan.chordlens'); do pkgutil --forget $id >/dev/null; done; " & ¬
  "killall -9 AudioComponentRegistrar 2>/dev/null; true"
try
  do shell script cmd with administrator privileges
on error errMsg number errNum
  if errNum is -128 then return
  display dialog "ChordLens could not be removed: " & errMsg with title "ChordLens Uninstaller" buttons {"OK"} with icon stop
  return
end try
if keepSettings is "Remove settings" then
  do shell script "rm -rf " & quoted form of (homeDir & "Library/Application Support/ChordLens")
end if
set me_ to POSIX path of (path to me)
do shell script "rm -rf " & quoted form of me_ & " >/dev/null 2>&1 &" with administrator privileges
display dialog "ChordLens has been removed. Restart your DAW to finish." with title "ChordLens Uninstaller" buttons {"Done"} default button "Done"
