#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Engine/Synth.h"
#include "Engine/Preset.h"
#include "PresetLibrary.h"

class VelvetProcessor : public juce::AudioProcessor {
public:
    VelvetProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VELVET"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // presets
    void loadPreset(int index, bool applyParams = true);     // message thread
    int currentPreset() const { return library.find(presetName(), presetCategory()); }   // -1 if the file is gone
    juce::String presetName() const { return apvts.state.getProperty("presetName").toString(); }
    juce::String presetCategory() const { return apvts.state.getProperty("presetCategory").toString(); }
    juce::String presetCharacter() const { return apvts.state.getProperty("presetCharacter").toString(); }
    PresetLibrary library;
    std::atomic<int> presetSerial{0};
    velvet::Params readParams() const;
    void writeParams(const velvet::Params&);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<float> outLevel{0.f};

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    velvet::Synth synth;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VelvetProcessor)
};
