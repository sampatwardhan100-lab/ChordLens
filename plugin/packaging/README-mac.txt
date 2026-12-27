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
3. Restart your DAW, or rescan plug-ins.

USING IT
- Own sound: load ChordLens as an instrument on a MIDI track. Play or record MIDI on
  that track and ChordLens shows and plays the chords with its piano or guitar.
- With your own sounds (like Scaler): in ChordLens open the Sound menu (speaker button)
  and choose "MIDI out" or "Both". Then:
    Logic Pro: on your instrument track, put "ChordLens MIDI" in the MIDI FX slot
               (above the instrument). Its chords play that instrument.
    Ableton:   on another MIDI track set "MIDI From" to the ChordLens track, choose
               "ChordLens" below it, and arm/monitor that track.
    Reaper:    route a MIDI send from the ChordLens track to the instrument track.
    Cubase:    on the instrument track, set its MIDI input to "ChordLens".
    FL Studio: in ChordLens's wrapper settings set an output port, and the same
               input port on the instrument.
- Drag MIDI: the "Drag MIDI" buttons (Chord and History panels) drag the chord or the
  whole progression onto a track as a MIDI clip. If a DAW doesn't take the drag,
  use History > Export > Download as MIDI.
- The History playback and MIDI export follow your project tempo.
- Your chords, key and sound settings are saved with the project.

If Logic doesn't list it: open Logic > Settings > Plug-in Manager, select ChordLens and
click "Reset & Rescan Selection".
