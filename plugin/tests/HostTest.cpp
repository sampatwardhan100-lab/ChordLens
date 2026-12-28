// Loads the built ChordLens VST3 like a DAW would and checks sound, MIDI out and saved state.
#include <juce_audio_processors/juce_audio_processors.h>
using namespace juce;

static int fails = 0;
static void check (bool ok, const String& what) { std::cout << (ok ? "PASS " : "FAIL ") << what << std::endl; if (! ok) ++fails; }

// The DAW wraps the plugin's own data (our JSON) inside its VST3 state; edit the JSON inside it.
static AudioPluginInstance* gPlugin = nullptr;
static String pluginJson (MemoryBlock& hostState, std::unique_ptr<XmlElement>& xml, MemoryBlock& comp)
{
    xml = AudioProcessor::getXmlFromBinary (hostState.getData(), (int) hostState.getSize());
    if (! xml) return {};
    auto* c = xml->getChildByName ("IComponent");
    if (! c) return {};
    comp.reset(); comp.fromBase64Encoding (c->getAllSubText());
    auto txt = String::fromUTF8 ((const char*) comp.getData(), (int) comp.getSize());
    return txt.fromFirstOccurrenceOf ("{", true, false).upToLastOccurrenceOf ("}", true, false);
}
static MemoryBlock stateWith (const String& out)
{
    MemoryBlock hs; gPlugin->getStateInformation (hs);
    std::unique_ptr<XmlElement> xml; MemoryBlock comp;
    auto json = pluginJson (hs, xml, comp);
    auto v = JSON::parse (json);
    if (auto* o = v.getDynamicObject()) { o->setProperty ("out", out); o->setProperty ("project", "{\"v5-history\":\"[]\"}"); }
    MemoryBlock nb; MemoryOutputStream mo (nb, false); mo.writeString (JSON::toString (v, true));
    xml->getChildByName ("IComponent")->deleteAllTextElements();
    xml->getChildByName ("IComponent")->addTextElement (nb.toBase64Encoding());
    MemoryBlock res; AudioProcessor::copyXmlToBinary (*xml, res);
    return res;
}

struct RunResult { float rms = 0; int noteOns = 0, noteOffs = 0; };

static RunResult run (AudioPluginInstance& p, const String& out, int note, bool guitar = false)
{
    ignoreUnused (guitar);
    if (out.isNotEmpty()) { auto s = stateWith (out); p.setStateInformation (s.getData(), (int) s.getSize()); }
    AudioBuffer<float> buf (2, 512);
    for (int b = 0; b < 400; ++b) { MidiBuffer m; buf.clear(); p.processBlock (buf, m); } // let earlier notes and reverb die away
    RunResult r; double sum = 0; long count = 0;
    for (int b = 0; b < 60; ++b)
    {
        MidiBuffer midi;
        if (b == 1) midi.addEvent (MidiMessage::noteOn (1, note, (uint8) 100), 10);
        if (b == 40) midi.addEvent (MidiMessage::noteOff (1, note), 0);
        buf.clear();
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 512; ++i) { auto v = buf.getSample (ch, i); sum += v * v; ++count; }
        for (const auto m : midi) { if (m.getMessage().isNoteOn()) ++r.noteOns; if (m.getMessage().isNoteOff()) ++r.noteOffs; }
    }
    r.rms = (float) std::sqrt (sum / (double) count);
    return r;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    if (argc < 2) { std::cout << "usage: HostTest path/to/ChordLens.vst3\n"; return 2; }
    VST3PluginFormat fmt;
    OwnedArray<PluginDescription> descs;
    fmt.findAllTypesForFile (descs, argv[1]);
    check (descs.size() == 1, "VST3 found: " + (descs.size() ? descs[0]->name + " / " + descs[0]->category + " / synth=" + String ((int) descs[0]->isInstrument) : String()));
    if (descs.isEmpty()) return 1;
    String err;
    auto t0 = Time::getMillisecondCounterHiRes();
    auto p = fmt.createInstanceFromDescription (*descs[0], 48000.0, 512, err);
    check (p != nullptr, "plugin loads " + err + " (" + String (Time::getMillisecondCounterHiRes() - t0, 0) + " ms)");
    if (! p) return 1;
    p->enableAllBuses();
    gPlugin = p.get();
    { MemoryBlock hs; p->getStateInformation (hs); std::unique_ptr<XmlElement> x; MemoryBlock c; std::cout << "state: " << pluginJson (hs, x, c).substring (0, 120) << std::endl; }
    p->prepareToPlay (48000.0, 512);

    auto own = run (*p, "", 60);
    check (own.rms > 0.002, "own sound plays (rms " + String (own.rms, 4) + ")");
    check (own.noteOns == 1 && own.noteOffs == 1, "own sound: notes still go out as MIDI");

    auto midiOnly = run (*p, "midi", 64);
    check (midiOnly.rms < 0.0005, "own sound off: silent (rms " + String (midiOnly.rms, 5) + ")");
    check (midiOnly.noteOns == 1 && midiOnly.noteOffs == 1, "own sound off: note passes through (" + String (midiOnly.noteOns) + " on, " + String (midiOnly.noteOffs) + " off)");

    auto both = run (*p, "both", 67);
    check (both.rms > 0.002 && both.noteOns == 1, "older 'both' setting: sound and MIDI");

    auto low = run (*p, "own", 24); auto high = run (*p, "own", 105);
    check (low.rms > 0.001 && high.rms > 0.0005, "lowest and highest notes sound (" + String (low.rms, 4) + ", " + String (high.rms, 4) + ")");

    { auto s = stateWith ("own"); p->setStateInformation (s.getData(), (int) s.getSize()); }
    {
        AudioBuffer<float> buf (2, 512); float peak = 0;
        auto s = stateWith ("own"); p->setStateInformation (s.getData(), (int) s.getSize());
        for (int b = 0; b < 40; ++b) { MidiBuffer m; if (b == 1) for (int n : { 40, 47, 52, 56, 59, 64 }) m.addEvent (MidiMessage::noteOn (1, n, (uint8) 127), 0);
            buf.clear(); p->processBlock (buf, m); peak = jmax (peak, buf.getMagnitude (0, 512)); }
        check (peak > 0.05 && peak < 1.0, "loud 6-note chord stays below clipping (peak " + String (peak, 3) + ")");
        MidiBuffer off; for (int n : { 40, 47, 52, 56, 59, 64 }) off.addEvent (MidiMessage::noteOff (1, n), 0); p->processBlock (buf, off);
    }
    MemoryBlock saved; p->getStateInformation (saved);
    std::unique_ptr<XmlElement> xml; MemoryBlock comp;
    auto js = JSON::parse (pluginJson (saved, xml, comp));
    check (js.getProperty ("out", "") == var ("own") && js.getProperty ("project", "").toString().contains ("v5-history"), "state saves output mode and project data");

    p->releaseResources();
    std::cout << (fails ? "SOME TESTS FAILED" : "ALL PASSED") << std::endl;
    return fails ? 1 : 0;
}
