#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class VelvetEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit VelvetEditor(VelvetProcessor&);
    ~VelvetEditor() override;
    void resized() override;
    void paint(juce::Graphics&) override;
    void showPage(int page);          // 0 PLAY, 1 SOUNDS, 2 EDIT (also used by the snapshot tool)
private:
    void timerCallback() override;
    struct Impl;
    std::unique_ptr<juce::LookAndFeel_V4> laf;   // declared first: destroyed last
    VelvetProcessor& proc;
    std::unique_ptr<Impl> impl;
    juce::ComponentBoundsConstrainer constrainer;
    int lastPreset = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VelvetEditor)
};
