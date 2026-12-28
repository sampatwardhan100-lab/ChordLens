ChordLens Plugin for Windows (64-bit, Windows 10 and 11)
=======================================================

INSTALL
1. Run ChordLens-Installer-...-Windows.exe and click through the wizard.
   If a blue "Windows protected your PC" box appears (it isn't paid-signed):
   click "More info", then "Run anyway".
2. "Everything" installs both parts; "Choose what to install" lets you tick them:
   - ChordLens app (Standalone), in the Start menu
   - VST3 plug-in, into C:\Program Files\Common Files\VST3 (found by every VST3 DAW)
3. Restart your DAW, or rescan plug-ins.

UPDATING
Just run the newer installer. It replaces the old version in the same places.

UNINSTALLING
Start menu > Uninstall ChordLens, or Windows Settings > Apps > ChordLens Plugin >
Uninstall. It removes the app and the VST3, and asks whether to remove your
settings too. Chords saved in your DAW projects stay.

USING IT
- Own sound: load ChordLens as an instrument on a MIDI track. Play or record MIDI on
  that track and ChordLens shows and plays the chords with its piano or guitar.
- MIDI out is always on: every note, from the DAW track and from playing in
  ChordLens, goes out as MIDI. Turn Own sound Off (Sound menu) to use only your
  own instruments, like Scaler. To play another instrument with it:
    Ableton:   on another MIDI track set "MIDI From" to the ChordLens track, choose
               "ChordLens" below it, and arm/monitor that track.
    Cubase:    on the instrument track, set its MIDI input to "ChordLens".
    FL Studio: in ChordLens's wrapper settings set an output port, and the same
               input port on the instrument.
    Reaper:    route a MIDI send from the ChordLens track to the instrument track.
- Record what you play IN ChordLens (mouse or computer keys a s d f...):
  Windows has no built-in way for a plugin to create a MIDI port, so install the
  free loopMIDI (tobias-erichsen.de), make a port, then in ChordLens choose it in
  Sound menu > Play into the DAW, and choose it as the input of the track you
  record on. (You can also route ChordLens's MIDI out as below.)
- Drag MIDI: drag any chord in History, the chord name or the chord box onto a track
  as a MIDI clip; the "Drag MIDI" button in History drags the whole progression. If a DAW doesn't take the drag, use History > Export.
- History playback and MIDI export follow your project tempo.
- Your chords, key and sound settings are saved with the project.

The plugin window uses Microsoft Edge WebView2, which is part of Windows 10 and 11.
