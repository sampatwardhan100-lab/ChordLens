#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

class ChordLensEditor : public juce::AudioProcessorEditor,
                        public juce::DragAndDropContainer,
                        private juce::Timer
{
public:
    explicit ChordLensEditor (ChordLensProcessor&);
    ~ChordLensEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void reloadPage();

private:
    juce::WebBrowserComponent::Options makeOptions();
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);
    void handleEvent (const juce::var& e);
    void saveFile (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion done);
    void openFile (juce::WebBrowserComponent::NativeFunctionCompletion done);
    void timerCallback() override;

    ChordLensProcessor& proc;
    juce::WebBrowserComponent web;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::File dragFile;
    std::vector<std::array<int, 3>> hostMidi;
    double lastBpm = -1.0;
    bool lastPlaying = false;
    int hostTick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordLensEditor)
};
