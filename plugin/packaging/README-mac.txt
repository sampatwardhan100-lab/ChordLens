ChordLens Plugin for Mac (Apple Silicon and Intel)
==================================================

INSTALL
1. Double-click ChordLens-Installer-...-Mac.pkg.
   If macOS says it "can't be opened" (it isn't paid-signed with Apple):
   open System Settings > Privacy & Security, scroll down, click "Open Anyway",
   then open the .pkg again.
2. Click through the installer. To install only some parts, click "Customize" on the
   Installation Type step and untick what you don't want. The parts are:
   - ChordLens.component        (AU, for Logic Pro, GarageBand, Ableton, Reaper...)
   - ChordLens MIDI.component   (AU MIDI FX, for Logic Pro)
   - ChordLens.vst3             (VST3, for Ableton, Cubase, FL Studio, Reaper...)
   - ChordLens.app              (Standalone, in Applications)
   - ChordLens Uninstaller.app  (in Applications)
3. Restart your DAW, or rescan plug-ins.

UPDATING
Just run the newer installer. It removes the old version first and puts the new one
in the same places, so there are never two copies.

UNINSTALLING
Open "ChordLens Uninstaller" in Applications (it's also in this download as
ChordLens Uninstaller.zip). It removes the app, the VST3 and both AUs, and asks
whether to remove your settings too. Chords saved in your DAW projects stay.

USING IT
- Own sound: load ChordLens as an instrument on a MIDI track. Play or record MIDI on
  that track and ChordLens shows and plays the chords with its piano or guitar.
- MIDI out is always on: every note, from the DAW track and from playing in
  ChordLens, goes out as MIDI. Turn Own sound Off (Sound menu) to use only your
  own instruments, like Scaler. To play another instrument with it:
    Logic Pro: put "ChordLens MIDI" in the instrument track's MIDI FX slot.
    Ableton:   on another MIDI track set "MIDI From" to the ChordLens track, choose
               "ChordLens" below it, and arm/monitor that track.
    Cubase:    on the instrument track, set its MIDI input to "ChordLens".
    FL Studio: in ChordLens's wrapper settings set an output port, and the same
               input port on the instrument.
    Reaper:    route a MIDI send from the ChordLens track to the instrument track.
- Record what you play IN ChordLens (mouse or computer keys a s d f...):
  ChordLens shows up as a MIDI keyboard called "ChordLens Keys" (Sound menu >
  Play into the DAW, on by default). Record on a track as you would with your
  hardware keyboard. Logic picks it up automatically; in Ableton turn on "Track"
  for ChordLens Keys in Settings > Link, Tempo & MIDI.
- Drag MIDI: drag any chord in History, the chord name or the chord box onto a track
  as a MIDI clip; the "Drag MIDI" button in History drags the whole progression. If a DAW doesn't take the drag,
  use History > Export > Download as MIDI.
- The History playback and MIDI export follow your project tempo.
- Your chords, key and sound settings are saved with the project.

If Logic doesn't list it: open Logic > Settings > Plug-in Manager, select ChordLens and
click "Reset & Rescan Selection".
