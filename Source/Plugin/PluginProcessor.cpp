#include "PluginProcessor.h"

using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;

juce::AudioProcessorValueTreeState::ParameterLayout VelvetProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<APC>(juce::ParameterID{"wave", 1}, "Wave", juce::StringArray{"Sine", "Saw"}, 1));
    l.add(std::make_unique<APF>(juce::ParameterID{"attack", 1}, "Attack",
        juce::NormalisableRange<float>(0.001f, 4.f, 0.f, 0.35f), 0.005f));
    l.add(std::make_unique<APF>(juce::ParameterID{"decay", 1}, "Decay",
        juce::NormalisableRange<float>(0.01f, 4.f, 0.f, 0.35f), 0.3f));
    l.add(std::make_unique<APF>(juce::ParameterID{"sustain", 1}, "Sustain",
        juce::NormalisableRange<float>(0.f, 1.f), 0.6f));
    l.add(std::make_unique<APF>(juce::ParameterID{"release", 1}, "Release",
        juce::NormalisableRange<float>(0.01f, 6.f, 0.f, 0.35f), 0.4f));
    l.add(std::make_unique<APF>(juce::ParameterID{"volume", 1}, "Volume",
        juce::NormalisableRange<float>(0.f, 1.f), 0.7f));
    return l;
}

VelvetProcessor::VelvetProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "VELVET", layout()) {}

void VelvetProcessor::prepareToPlay(double sr, int) { synth.prepare(sr); }

void VelvetProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buf.clear();

    auto& p = synth.params;
    p.wave = apvts.getRawParameterValue("wave")->load() > 0.5f ? velvet::Wave::Saw : velvet::Wave::Sine;
    p.attack = apvts.getRawParameterValue("attack")->load();
    p.decay = apvts.getRawParameterValue("decay")->load();
    p.sustain = apvts.getRawParameterValue("sustain")->load();
    p.release = apvts.getRawParameterValue("release")->load();
    p.volume = apvts.getRawParameterValue("volume")->load();

    const int n = buf.getNumSamples();
    int pos = 0;
    auto renderTo = [&](int end) {
        if (end > pos) { synth.render(buf.getWritePointer(0) + pos, end - pos); pos = end; }
    };
    for (const auto m : midi) {
        renderTo(m.samplePosition);
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) synth.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) synth.noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) synth.allNotesOff();
    }
    renderTo(n);
    if (buf.getNumChannels() > 1) buf.copyFrom(1, 0, buf, 0, 0, n);
}

juce::AudioProcessorEditor* VelvetProcessor::createEditor() {
    return new juce::GenericAudioProcessorEditor(*this); // phase 1: placeholder UI
}

void VelvetProcessor::getStateInformation(juce::MemoryBlock& dest) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void VelvetProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetProcessor(); }
