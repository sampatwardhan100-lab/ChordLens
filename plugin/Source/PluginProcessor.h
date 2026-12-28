#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <atomic>
#include <vector>

#ifndef CL_MIDI_FX
 #define CL_MIDI_FX 0
#endif

// One MIDI event coming from the plugin window (a note it played)
struct UiNote
{
    uint8_t status = 0, data1 = 0, data2 = 0;
    int instrument = 0; // 0 piano, 1 guitar
};

class ChordLensProcessor : public juce::AudioProcessor
{
public:
    ChordLensProcessor();
    ~ChordLensProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return CL_MIDI_FX != 0; }
    double getTailLengthSeconds() const override { return CL_MIDI_FX ? 0.0 : 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- called from the plugin window (message thread) ----
    void uiNoteOn (int note, float velocity, int instrument);
    void uiNoteOff (int note, int instrument);
    void uiAllOff();
    void setOutputMode (const juce::String& mode); // "own", "midi", "both"
    void setVolumeDb (float db)      { volumeGain.store (juce::Decibels::decibelsToGain (db, -60.0f)); volumeDb = db; }
    void setReverb (float percent)   { reverbAmount.store (juce::jlimit (0.0f, 1.0f, percent / 100.0f)); reverbPct = percent; }
    void setMuted (bool m)           { muted.store (m); }
    void setPatch (const juce::String& p) { hostPatchGuitar.store (p == "guitar"); patchName = p; }

    // "Play into the DAW": notes played in the window also go to a MIDI port the DAW can record
    // ("virtual" = our own ChordLens Keys port on Mac/Linux, otherwise an output device id, "" = off)
    void setKeysPort (const juce::String& id);
    juce::String getKeysPort() const { return keysPortId; }
    static bool canMakeVirtualPort();
    static juce::var listMidiPorts();

    // Host MIDI for the window to show (drained by the editor's timer)
    void popHostMidi (std::vector<std::array<int, 3>>& out);

    double getHostBpm() const      { return hostBpm.load(); }
    bool isHostPlaying() const     { return hostPlaying.load(); }

    // Saved with the DAW project / on this computer
    juce::String projectStore;
    juce::String loadGlobalStore() const;
    void saveGlobalStore (const juce::String& json) const;
    juce::String outputMode() const { return outMode; }

    static juce::File appDataFolder();

private:
    void loadSamples();

    juce::Synthesiser piano, guitar;
    juce::Reverb reverb;
    std::atomic<float> volumeGain { 0.4f }, reverbAmount { 0.25f };
    float volumeDb = -8.0f, reverbPct = 25.0f;
    juce::String patchName { "grand" }, outMode { CL_MIDI_FX ? "midi" : "own" };
    std::atomic<bool> muted { false }, hostPatchGuitar { false };
    std::atomic<bool> playOwn { CL_MIDI_FX == 0 }, sendMidi { CL_MIDI_FX != 0 };
    std::atomic<bool> flushNotes { false };

    std::unique_ptr<juce::MidiOutput> keysOut;
    std::atomic<bool> keysOn { false };
    juce::String keysPortId;
    std::array<std::atomic<juce::uint32>, 128> sentOnAt {}, sentOffAt {}; // to ignore our own notes coming back
    bool isEcho (const juce::MidiMessage& m) const;
    void sendKeys (const juce::MidiMessage& m);

    // window -> audio thread
    juce::SpinLock uiLock;
    std::vector<UiNote> uiQueue;
    std::array<bool, 128> midiOutOn {};

    // audio thread -> window
    juce::SpinLock hostLock;
    std::vector<std::array<int, 3>> hostQueue;

    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> hostPlaying { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordLensProcessor)
};
