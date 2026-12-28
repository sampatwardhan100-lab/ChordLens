<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="brand/chordlens-logo-on-dark.svg">
    <img src="brand/chordlens-logo-on-light.svg" alt="ChordLens" width="360">
  </picture>
</p>

# ChordLens

**See any chord from every angle.** Play a MIDI keyboard, tap the on-screen piano, click the guitar neck or load a MIDI file, and ChordLens names the chord. It shows that chord on a fretboard, a grand staff, a guitar chord box and a falling-notes roll, all at once.

**Live app (v4):** https://sampatwardhan100-lab.github.io/ChordLens/

**Version 5.0 (testing):** https://sampatwardhan100-lab.github.io/ChordLens/next/ adds Type a chord, History and progressions, transpose and capo helper, a scale overlay, smarter guitar shapes, Hold, left-handed mode, sharps/flats choice, a quick tour, and works offline.

Move panels by their ⠿ handle, resize them by dragging the gaps, and save your own layouts under **Views**. The previous version 3.2 is kept at https://sampatwardhan100-lab.github.io/ChordLens/v3.2/

![ChordLens screenshot](screenshot.png)

## Download the plugin and app (VST3, AU, Standalone)

| | Download | Installs |
|---|---|---|
| **Mac** (Apple Silicon + Intel) | [ChordLens-Installer-Mac.zip](https://github.com/sampatwardhan100-lab/ChordLens/releases/latest/download/ChordLens-Installer-Mac.zip) | App, VST3, AU, AU MIDI FX for Logic |
| **Windows** 10/11 (64-bit) | [ChordLens-Installer-Windows.zip](https://github.com/sampatwardhan100-lab/ChordLens/releases/latest/download/ChordLens-Installer-Windows.zip) | App, VST3 |

These links always give the newest version. All versions are on the [Releases page](https://github.com/sampatwardhan100-lab/ChordLens/releases). Unzip, then open the `.pkg` (Mac) or `.exe` (Windows). The installers aren't paid-signed yet. On a Mac use System Settings › Privacy & Security › **Open Anyway**. On Windows use **More info › Run anyway**.


## Features

- **Your layout:** every section (Chord, Chord box, Staff, Voicings, Neck, Fretboard map) can be dragged by its ⠿ handle, set to ⅓, ½, ⅔ or full width, and shown or hidden from **Views**. Your layout is remembered.
- **Keys dock:** the keyboard and falling-notes roll stay fixed at the bottom, sized for fingers on iPad and iPhone, with octave arrows. Multi-touch chords never scroll or zoom the page.
- **Play with your computer keyboard:** A S D F G H J K L ; ' are the white keys and W E T Y U O P the black keys (R and I stay empty). Z/X shift the octave, C/V set velocity, and Shift holds the sustain pedal. Works on a Mac or with a keyboard on the iPad. The letters show on the on-screen keys, and ⋯ → Keyboard shortcuts shows the full map.
- **Chord detection** covers triads, 6ths, 7ths, 9ths, 11ths, 13ths, sus, altered and slash chords, with alternative readings.
- **Key-aware spelling.** Flat keys spell with flats and sharp keys with sharps, on screen and on the staff.
- **Roman numerals** in any major or minor key (ii7, V7, vii°, bIII and so on).
- **Guitar neck and chord box** (themed, root highlighted, barres and fingering shown) with six tunings, capo, a notes/intervals view, strum, arpeggio and presets.
- **Voicing finder.** It suggests playable shapes for whatever chord is sounding, in your tuning and capo, with tab.
- **MIDI in:** hardware MIDI keyboards (Chrome, Edge), with velocity and sustain pedal.
- **Load MIDI files:** open or drag in a `.mid` file and watch every view follow along. You get play/pause, restart, 1x/0.75x/0.5x speed and a seek bar. Seeking shows the chord at that moment.
- **Export** the chord diagram as PNG or SVG, or the current chord as a MIDI file.
- **Capture** records the page with sound to a video file (desktop browsers).
- **Real instrument sounds:** a recorded grand piano and acoustic guitar (the guitar neck always uses the guitar), plus synth patches. Volume and reverb apply to everything. The samples load from the `samples/` folder. If the file is opened straight from disk, the app falls back to synth sounds.
- **Themes:** six presets or your own colours. Settings are remembered on each device.

## Using it

It's a single file: `index.html`. Open it in a browser or use the live link. Nothing to install.

Hardware MIDI needs a browser with Web MIDI (Chrome or Edge on desktop or Android). On iPhone and iPad, use the on-screen piano, the guitar neck or MIDI files.

## Desktop app and DAW plugin
- **Desktop app** for Mac and Windows: see [`desktop/`](desktop/).
- **DAW plugin** (VST3, AU, AU MIDI FX for Logic, Standalone), with its own sound or MIDI out to any instrument: see [`plugin/`](plugin/).

## Coming soon

Audio Extract, recording takes, the auto-voicing engine (sidebar), keyboard split and other tunings.

---

## Credits

- Logo and app icon: `brand/` folder.
- Piano samples: VSO2 (Versilian Studios Orchestra), CC0.
- Acoustic guitar samples: University of Iowa Electronic Music Studios.
- Both via [tonejs-instruments](https://github.com/nbrosowsky/tonejs-instruments) (MIT). Re-encoded to short mono MP3s for this app.
- Audio engine: [Tone.js](https://tonejs.github.io/).

Formerly FretHarmonix. Made by Sameer Patwardhan.
