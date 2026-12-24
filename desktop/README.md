# ChordLens desktop (Mac + Windows)

The same ChordLens app, packaged as a normal program with everything built in (works offline, MIDI keyboards work).

Builds are made automatically by GitHub (see `.github/workflows/desktop.yml`) and attached to the repo's **Releases** page.

**First open (free, unsigned builds):**
- **Mac:** right-click ChordLens → **Open** → **Open**. If macOS says the app is "damaged", open Terminal and run `xattr -cr /Applications/ChordLens.app`, then open it again.
- **Windows:** on the blue SmartScreen box click **More info** → **Run anyway**.

To build by hand: copy `samples/`, `vendor/` and `brand/` from the repo root into `desktop/app/`, then `npm install` and `npm run dist:mac` (on a Mac) or `npm run dist:win`.
