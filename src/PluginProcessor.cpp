#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace vocalai;

VocalAIProcessor::VocalAIProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter ("bypass"));
}

bool VocalAIProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto& o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && o == l.getMainInputChannelSet();
}

static float peakOf (const juce::AudioBuffer<float>& b)
{
    float p = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        p = juce::jmax (p, b.getMagnitude (c, 0, b.getNumSamples()));
    return p;
}

void VocalAIProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    atomicMax (inPeak, peakOf (buffer));
    // Phase 1: the audio is passed through untouched. The effect engine arrives in phase 2.
    atomicMax (outPeak, peakOf (buffer));
}

void VocalAIProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const float p = peakOf (buffer);
    atomicMax (inPeak, p);
    atomicMax (outPeak, p);
}

juce::AudioProcessorEditor* VocalAIProcessor::createEditor() { return new VocalAIEditor (*this); }

void VocalAIProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presetIndex, nullptr);
    state.setProperty ("keyKnown", keyKnown, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void VocalAIProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            presetIndex = juce::jlimit (0, (int) presets().size() - 1, (int) tree.getProperty ("preset", 0));
            keyKnown = (bool) tree.getProperty ("keyKnown", false);
            apvts.replaceState (tree);
        }
}

void VocalAIProcessor::setNorm (const juce::String& id, float n)
{
    if (auto* p = param (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n));
        p->endChangeGesture();
    }
}

float VocalAIProcessor::getNorm (const juce::String& id) const
{
    auto* p = param (id);
    return p != nullptr ? p->getValue() : 0.0f;
}

void VocalAIProcessor::setModuleValues (int m, const std::array<float, 4>& pos)
{
    for (int k = 0; k < kModules[(size_t) m].numKnobs; ++k)
        setNorm (knobParamId (m, k), pos[(size_t) k] * 0.01f);
}

void VocalAIProcessor::applyPreset (int index)
{
    index = juce::jlimit (0, (int) presets().size() - 1, index);
    const auto& p = presets()[(size_t) index];
    for (int m = 0; m < kNumModules; ++m)
    {
        std::array<float, 4> v {};
        if (p.hasPos[(size_t) m]) v = p.pos[(size_t) m];
        else for (int k = 0; k < 4; ++k) v[(size_t) k] = kModules[(size_t) m].knobs[(size_t) k].defaultPos;
        setModuleValues (m, v);
        setModuleOn (m, p.on[(size_t) m]);
    }
    presetIndex = index;
    fixedMask = 0;
}

VocalAIProcessor::Snap VocalAIProcessor::snapshot() const
{
    Snap s;
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (r->paramID != "bypass")
                s.vals.push_back (r->getValue());
    s.fixedMask = fixedMask;
    s.preset = presetIndex;
    return s;
}

void VocalAIProcessor::restore (const Snap& s)
{
    size_t i = 0;
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (r->paramID != "bypass" && i < s.vals.size())
            {
                r->beginChangeGesture();
                r->setValueNotifyingHost (s.vals[i++]);
                r->endChangeGesture();
            }
    fixedMask = s.fixedMask;
    presetIndex = s.preset;
}

void VocalAIProcessor::pushUndo()
{
    undoStack.push_back (snapshot());
    if (undoStack.size() > 20) undoStack.erase (undoStack.begin());
}

void VocalAIProcessor::undo()
{
    if (undoStack.empty()) return;
    restore (undoStack.back());
    undoStack.pop_back();
}

void VocalAIProcessor::toggleAB()
{
    auto now = snapshot();
    if (otherValid) restore (otherSlot);
    otherSlot = now;
    otherValid = true;
    abIsB = ! abIsB;
}

#ifndef VOCALAI_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalAIProcessor(); }
#endif
