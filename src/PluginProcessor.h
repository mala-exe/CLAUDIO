#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>
#include "Params.h"

class VocalAIProcessor : public juce::AudioProcessor
{
public:
    VocalAIProcessor();
    ~VocalAIProcessor() override = default;

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VOCAL AI"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- meters (audio thread writes, UI reads and resets) ----
    float takeInPeak()  { return inPeak.exchange (0.0f); }
    float takeOutPeak() { return outPeak.exchange (0.0f); }

    // ---- parameter helpers (message thread) ----
    juce::RangedAudioParameter* param (const juce::String& id) const { return apvts.getParameter (id); }
    void setNorm (const juce::String& id, float norm01);
    float getNorm (const juce::String& id) const;
    bool isModuleOn (int module) const { return getNorm (vocalai::onParamId (module)) > 0.5f; }
    void setModuleOn (int module, bool on) { setNorm (vocalai::onParamId (module), on ? 1.0f : 0.0f); }
    void setModuleValues (int module, const std::array<float, 4>& pos01to100);
    bool isBypassed() const { return bypassParam->get(); }

    void applyPreset (int index);
    int currentPreset() const { return presetIndex; }

    // ---- undo / A-B (message thread) ----
    struct Snap { std::vector<float> vals; uint32_t fixedMask = 0; int preset = 0; };
    Snap snapshot() const;
    void restore (const Snap&);
    void pushUndo();
    bool canUndo() const { return ! undoStack.empty(); }
    void undo();
    void toggleAB();
    char abSlot() const { return abIsB ? 'B' : 'A'; }

    uint32_t fixedMask = 0;      // problems already fixed (phase 3 will drive this from real analysis)
    bool keyKnown = false;       // true once a key was detected or chosen
    juce::AudioProcessorValueTreeState apvts;

private:
    static void atomicMax (std::atomic<float>& a, float v)
    {
        float cur = a.load (std::memory_order_relaxed);
        while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
    }

    juce::AudioParameterBool* bypassParam = nullptr;
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    int presetIndex = 0;
    std::vector<Snap> undoStack;
    Snap otherSlot;
    bool otherValid = false, abIsB = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalAIProcessor)
};
