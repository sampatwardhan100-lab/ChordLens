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
To remove it: Windows Settings > Apps > ChordLens Plugin > Uninstall.

USING IT
- Own sound: load ChordLens as an instrument on a MIDI/instrument track. Play or
  record MIDI and it shows and plays the chords with its piano or guitar.
- With your own sounds (like Scaler): in ChordLens open the Sound menu (speaker button)
  and choose "MIDI out" or "Both". Then:
    Ableton:   on another MIDI track set "MIDI From" to the ChordLens track, choose
               "ChordLens" below it, and arm/monitor that track.
    Cubase:    on the instrument track, set its MIDI input to "ChordLens".
    FL Studio: open ChordLens's wrapper settings (gear), set an Output port number,
               and set the same Input port on the instrument you want to play.
    Reaper:    route a MIDI send from the ChordLens track to the instrument track.
    Studio One: set the instrument track's input to ChordLens.
- Drag MIDI: the "Drag MIDI" buttons drag the chord or the whole progression onto a
  track as a MIDI clip. If a DAW doesn't take the drag, use History > Export.
- History playback and MIDI export follow your project tempo.
- Your chords, key and sound settings are saved with the project.

The plugin window uses Microsoft Edge WebView2, which is part of Windows 10 and 11.
