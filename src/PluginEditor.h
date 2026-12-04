#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include "PluginProcessor.h"

class VocalAIEditor : public juce::AudioProcessorEditor
{
public:
    explicit VocalAIEditor (VocalAIProcessor&);
    ~VocalAIEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // used by the screenshot tool only
    void testSelectModule (int m);
    void testShowAnalysis();
    void testSetListening (bool on);

    struct Impl;
private:
    std::unique_ptr<Impl> impl;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalAIEditor)
};
