# ChordLens Plugin (VST3, AU, Standalone)

ChordLens inside your DAW. Put it on a MIDI track and it shows every chord on that track
(name, Roman numeral, guitar box, voicings, neck, keys, staff) and plays it with its own
recorded piano or guitar, or sends the chords out as MIDI to any other instrument, like Scaler.

| Build | Mac (Apple Silicon + Intel) | Windows 64-bit |
|---|---|---|
| VST3 | yes | yes |
| AU instrument | yes | – |
| AU MIDI FX (for Logic) | yes, "ChordLens MIDI" | – |
| Standalone app | yes | yes |
| AAX (Pro Tools) | later (needs Avid developer signing) | later |

## Features
- **Own sound on/off**, with MIDI out always carrying every note (DAW track and window).
- **Play into the DAW**: on Mac, ChordLens appears as a MIDI keyboard ("ChordLens Keys") so the DAW records what you play in the window. On Windows it can use a loopback port such as loopMIDI.
- **DAW MIDI in**: chords from the track appear live. Notes from the DAW are played once (never doubled).
- **Drag MIDI**: drag any History chord, the chord name or chord box, or the whole progression onto a track as a MIDI clip.
- **Follows the project tempo**: History playback and MIDI export use the DAW's BPM.
- **Saved with the project**: history, key, sound and output mode. Layouts and preferences are kept on this computer.
- Works fully offline. Everything (page, Tone.js, samples) is built into the plugin.

## How it's built
- `Source/`: JUCE 8 C++. A sampler built from the same piano and guitar recordings, a soft limiter and reverb, MIDI routing, state and a WebView window.
- `resources/index.html`: the ChordLens page with `ui/clhost.js` (the bridge) added. It's generated from the app's master template and made ASCII-only so no web view can garble it.
- `resources/samples/`: piano (VSO2, CC0) and guitar (University of Iowa via tonejs-instruments, MIT) as mono Ogg.
- `tests/HostTest.cpp`: loads the built VST3 like a DAW and checks own sound, MIDI out, both, clipping and saved state.

Builds run on GitHub: **Actions → Plugin (VST3, AU, Standalone) → Run workflow**. The Mac installer (`.pkg` wizard) and the Windows installer (`.exe` wizard) appear under **Artifacts**. Both let you choose Standalone, VST3 and AU parts.

Local build: `cmake -S plugin -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build` (JUCE 8.0.12 is downloaded automatically).

Unsigned free builds. Mac: System Settings → Privacy & Security → Open Anyway. Windows: More info → Run anyway.

JUCE is used under its free Starter licence.
