#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

ChordLensProcessor::ChordLensProcessor()
    : AudioProcessor (CL_MIDI_FX ? BusesProperties()
                                 : BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true))
{
    uiQueue.reserve (512);
    hostQueue.reserve (512);
    setVolumeDb (-8.0f);
   #if ! CL_MIDI_FX
    loadSamples();
   #endif
}

File ChordLensProcessor::appDataFolder()
{
    auto f = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("ChordLens");
    f.createDirectory();
    return f;
}

String ChordLensProcessor::loadGlobalStore() const
{
    auto f = appDataFolder().getChildFile ("settings.json");
    return f.existsAsFile() ? f.loadFileAsString() : String ("{}");
}

void ChordLensProcessor::saveGlobalStore (const String& json) const
{
    appDataFolder().getChildFile ("settings.json").replaceWithText (json);
}

//==============================================================================
// Sampler: the same recorded piano and guitar as the web app
void ChordLensProcessor::loadSamples()
{
    AudioFormatManager formats;
    formats.registerBasicFormats();

    struct Zone { int root; const char* data; int size; };
    std::vector<Zone> pianoZones, guitarZones;

    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    auto noteNumber = [] (String n) -> int // "Ds4" -> 63
    {
        n = n.replace ("s", "#");
        const int octave = (int) n.getLastCharacter() - (int) '0';
        auto name = n.dropLastCharacters (1);
        for (int i = 0; i < 12; ++i)
            if (name == names[i]) return (octave + 1) * 12 + i;
        return -1;
    };

    for (int i = 0; i < CLData::namedResourceListSize; ++i)
    {
        String file (CLData::originalFilenames[i]);
        if (! file.endsWith (".ogg")) continue;
        int size = 0;
        auto* data = CLData::getNamedResource (CLData::namedResourceList[i], size);
        auto base = file.upToLastOccurrenceOf (".", false, false);
        auto kind = base.upToFirstOccurrenceOf ("_", false, false);
        auto root = noteNumber (base.fromFirstOccurrenceOf ("_", false, false));
        if (root < 0 || data == nullptr) continue;
        (kind == "piano" ? pianoZones : guitarZones).push_back ({ root, data, size });
    }

    auto build = [&formats] (Synthesiser& synth, std::vector<Zone>& zones, double release)
    {
        std::sort (zones.begin(), zones.end(), [] (auto& a, auto& b) { return a.root < b.root; });
        for (int v = 0; v < 32; ++v)
            synth.addVoice (new SamplerVoice());
        for (size_t z = 0; z < zones.size(); ++z)
        {
            // each recording covers the notes closest to it
            int lo = z == 0 ? 0 : (zones[z - 1].root + zones[z].root) / 2 + 1;
            int hi = z + 1 == zones.size() ? 127 : (zones[z].root + zones[z + 1].root) / 2;
            BigInteger range;
            range.setRange (lo, hi - lo + 1, true);
            auto stream = std::make_unique<MemoryInputStream> (zones[z].data, (size_t) zones[z].size, false);
            if (std::unique_ptr<AudioFormatReader> reader { formats.createReaderFor (std::move (stream)) })
                synth.addSound (new SamplerSound ("z" + String (zones[z].root), *reader, range, zones[z].root, 0.002, release, 8.0));
        }
    };
    build (piano, pianoZones, 1.2);
    build (guitar, guitarZones, 1.5);
}

//==============================================================================
void ChordLensProcessor::prepareToPlay (double sampleRate, int)
{
    piano.setCurrentPlaybackSampleRate (sampleRate);
    guitar.setCurrentPlaybackSampleRate (sampleRate);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

bool ChordLensProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
   #if CL_MIDI_FX
    ignoreUnused (layouts);
    return true;
   #else
    auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
   #endif
}

void ChordLensProcessor::setOutputMode (const String& mode)
{
   #if CL_MIDI_FX
    ignoreUnused (mode);
   #else
    // "own" (or the old "both"): own sound on; "midi": own sound off. MIDI out always carries every note.
    auto m = mode == "midi" ? String ("midi") : String ("own");
    if (m != outMode)
    {
        outMode = m;
        playOwn.store (m != "midi");
        flushNotes.store (true);
    }
   #endif
}

//==============================================================================
bool ChordLensProcessor::canMakeVirtualPort()
{
   #if JUCE_MAC || JUCE_LINUX || JUCE_IOS
    return true;
   #else
    return false;
   #endif
}

var ChordLensProcessor::listMidiPorts()
{
    Array<var> ports;
    for (auto& d : MidiOutput::getAvailableDevices())
    {
        if (d.name.startsWith ("ChordLens Keys")) continue; // our own port(s)
        auto* o = new DynamicObject();
        o->setProperty ("id", d.identifier);
        o->setProperty ("name", d.name);
        ports.add (var (o));
    }
    auto* r = new DynamicObject();
    r->setProperty ("virtual", canMakeVirtualPort());
    r->setProperty ("ports", ports);
    return var (r);
}

void ChordLensProcessor::setKeysPort (const String& id)
{
    if (id == keysPortId && (keysOut != nullptr || id.isEmpty())) return;
    keysOn.store (false);
    if (keysOut) keysOut->sendMessageNow (MidiMessage::allNotesOff (1));
    keysOut.reset();
    keysPortId = id;
    if (id == "virtual")
    {
       #if JUCE_MAC || JUCE_LINUX || JUCE_IOS
        keysOut = MidiOutput::createNewDevice ("ChordLens Keys");
       #endif
    }
    else if (id.isNotEmpty())
        keysOut = MidiOutput::openDevice (id);
    keysOn.store (keysOut != nullptr);
}

void ChordLensProcessor::sendKeys (const MidiMessage& m)
{
    if (! keysOut) return;
    const auto now = Time::getMillisecondCounter();
    if (m.isNoteOn()) sentOnAt[(size_t) m.getNoteNumber()].store (now);
    else if (m.isNoteOff()) sentOffAt[(size_t) m.getNoteNumber()].store (now);
    keysOut->sendMessageNow (m);
}

bool ChordLensProcessor::isEcho (const MidiMessage& m) const
{
    if (! keysOn.load() || ! m.isNoteOnOrOff()) return false;
    const auto now = Time::getMillisecondCounter();
    const auto& at = m.isNoteOn() ? sentOnAt : sentOffAt;
    const auto t = at[(size_t) m.getNoteNumber()].load();
    return t != 0 && now - t < 400; // the DAW sent our own note straight back
}

void ChordLensProcessor::uiNoteOn (int note, float velocity, int instrument)
{
    sendKeys (MidiMessage::noteOn (1, jlimit (0, 127, note), (uint8) jlimit (1, 127, roundToInt (velocity * 127.0f))));
    const SpinLock::ScopedLockType sl (uiLock);
    uiQueue.push_back ({ (uint8_t) 0x90, (uint8_t) jlimit (0, 127, note),
                         (uint8_t) jlimit (1, 127, roundToInt (velocity * 127.0f)), instrument });
}

void ChordLensProcessor::uiNoteOff (int note, int instrument)
{
    sendKeys (MidiMessage::noteOff (1, jlimit (0, 127, note)));
    const SpinLock::ScopedLockType sl (uiLock);
    uiQueue.push_back ({ (uint8_t) 0x80, (uint8_t) jlimit (0, 127, note), (uint8_t) 0, instrument });
}

void ChordLensProcessor::uiAllOff()
{
    if (keysOut) keysOut->sendMessageNow (MidiMessage::allNotesOff (1));
    const SpinLock::ScopedLockType sl (uiLock);
    uiQueue.push_back ({ (uint8_t) 0xB0, (uint8_t) 123, (uint8_t) 0, -1 });
}

void ChordLensProcessor::popHostMidi (std::vector<std::array<int, 3>>& out)
{
    const SpinLock::ScopedLockType sl (hostLock);
    out.insert (out.end(), hostQueue.begin(), hostQueue.end());
    hostQueue.clear();
}

//==============================================================================
void ChordLensProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) hostBpm.store (*bpm);
            hostPlaying.store (pos->getIsPlaying());
        }

    const bool own = playOwn.load() && ! CL_MIDI_FX;
    const bool thru = true; // every note goes out as MIDI, whatever the sound setting
    MidiBuffer out, pianoIn, guitarIn;
    const bool hostGuitar = hostPatchGuitar.load();

    if (flushNotes.exchange (false))
    {
        for (int k = 0; k < 128; ++k)
            if (midiOutOn[(size_t) k]) { out.addEvent (MidiMessage::noteOff (1, k), 0); midiOutOn[(size_t) k] = false; }
        piano.allNotesOff (0, true);
        guitar.allNotesOff (0, true);
    }

    // 1. MIDI from the DAW track: show it, play it, pass it on
    {
        const SpinLock::ScopedTryLockType tl (hostLock);
        for (const auto meta : midi)
        {
            const auto msg = meta.getMessage();
            if (isEcho (msg)) continue; // our own note, already shown, played and sent
            if (tl.isLocked() && hostQueue.size() < 4096 && (msg.isNoteOnOrOff() || msg.isSustainPedalOn() || msg.isSustainPedalOff()))
            {
                const auto* raw = msg.getRawData();
                hostQueue.push_back ({ raw[0] & 0xF0, raw[1], msg.getRawDataSize() > 2 ? raw[2] : 0 });
            }
            if (own) (hostGuitar ? guitarIn : pianoIn).addEvent (msg, meta.samplePosition);
            if (thru || CL_MIDI_FX) out.addEvent (msg, meta.samplePosition);
        }
    }

    // 2. Notes played in the ChordLens window
    {
        const SpinLock::ScopedTryLockType tl (uiLock);
        if (tl.isLocked())
        {
            for (const auto& e : uiQueue)
            {
                if (e.status == 0xB0) // all notes off
                {
                    piano.allNotesOff (0, true);
                    guitar.allNotesOff (0, true);
                    for (int k = 0; k < 128; ++k)
                        if (midiOutOn[(size_t) k]) { out.addEvent (MidiMessage::noteOff (1, k), 0); midiOutOn[(size_t) k] = false; }
                    continue;
                }
                auto msg = e.status == 0x90 ? MidiMessage::noteOn (1, e.data1, (uint8_t) e.data2)
                                            : MidiMessage::noteOff (1, e.data1);
                if (own) (e.instrument == 1 ? guitarIn : pianoIn).addEvent (msg, 0);
                if (thru)
                {
                    auto& on = midiOutOn[(size_t) e.data1];
                    if (e.status == 0x90)
                    {
                        if (on) out.addEvent (MidiMessage::noteOff (1, e.data1), 0);
                        out.addEvent (msg, 0); on = true;
                    }
                    else if (on) { out.addEvent (msg, 0); on = false; }
                }
            }
            uiQueue.clear();
        }
    }

   #if ! CL_MIDI_FX
    if (buffer.getNumChannels() > 0)
    {
        piano.renderNextBlock (buffer, pianoIn, 0, n);
        guitar.renderNextBlock (buffer, guitarIn, 0, n);

        if (buffer.getNumChannels() > 1)
        {
            Reverb::Parameters p;
            const float amt = reverbAmount.load();
            p.roomSize = 0.78f; p.damping = 0.45f; p.width = 1.0f;
            p.wetLevel = amt * 0.45f; p.dryLevel = 1.0f - amt * 0.25f;
            reverb.setParameters (p);
            reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
        }
        // level, then a soft limiter so big chords never clip
        const float g = muted.load() ? 0.0f : volumeGain.load() * 0.7f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            for (int i = 0; i < n; ++i) d[i] = std::tanh (d[i] * g);
        }
    }
   #else
    ignoreUnused (n);
   #endif

    midi.swapWith (out);
}

//==============================================================================
void ChordLensProcessor::getStateInformation (MemoryBlock& destData)
{
    auto* o = new DynamicObject();
    o->setProperty ("project", projectStore);
    o->setProperty ("out", outMode);
    o->setProperty ("vol", volumeDb);
    o->setProperty ("verb", reverbPct);
    o->setProperty ("patch", patchName);
    MemoryOutputStream mo (destData, false);
    mo.writeString (JSON::toString (var (o), true));
}

void ChordLensProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    MemoryInputStream mi (data, (size_t) sizeInBytes, false);
    auto v = JSON::parse (mi.readString());
    if (! v.isObject()) return;
    projectStore = v.getProperty ("project", "{}").toString();
    setOutputMode (v.getProperty ("out", outMode).toString());
    setVolumeDb ((float) (double) v.getProperty ("vol", -8.0));
    setReverb ((float) (double) v.getProperty ("verb", 25.0));
    setPatch (v.getProperty ("patch", "grand").toString());
    if (auto* ed = dynamic_cast<ChordLensEditor*> (getActiveEditor()))
        ed->reloadPage();
}

juce::AudioProcessorEditor* ChordLensProcessor::createEditor() { return new ChordLensEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordLensProcessor(); }
