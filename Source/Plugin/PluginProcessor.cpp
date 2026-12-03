#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using Range = juce::NormalisableRange<float>;

juce::StringArray names(const char* const* n, int c) { juce::StringArray a; for (int i = 0; i < c; ++i) a.add(n[i]); return a; }
}

juce::AudioProcessorValueTreeState::ParameterLayout VelvetProcessor::layout() {
    using namespace velvet;
    const velvet::Params d;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    int v = 1;
    auto F = [&](const char* id, const char* nm, Range r, float def) { l.add(std::make_unique<APF>(juce::ParameterID{id, v}, nm, r, def)); };
    auto B = [&](const char* id, const char* nm, bool def) { l.add(std::make_unique<APB>(juce::ParameterID{id, v}, nm, def)); };
    l.add(std::make_unique<APC>(juce::ParameterID{"waveA", v}, "Osc A Wave", names(waveNames(), kNumWaves), d.waveA));
    l.add(std::make_unique<APC>(juce::ParameterID{"waveB", v}, "Osc B Wave", names(waveNames(), kNumWaves), d.waveB));
    F("posA", "Osc A Position", Range(0, 100), d.posA);   F("posB", "Osc B Position", Range(0, 100), d.posB);
    F("detA", "Osc A Detune", Range(0, 50), d.detA);      F("detB", "Osc B Detune", Range(0, 50), d.detB);
    F("levA", "Osc A Level", Range(-60, 0), d.levA);      F("levB", "Osc B Level", Range(-60, 0), d.levB);
    F("semiB", "Osc B Semitones", Range(-24, 24, 1), d.semiB);
    F("sub", "Sub", Range(-60, 0), d.sub);                F("noise", "Noise", Range(-60, 0), d.noise);
    F("glide", "Glide", Range(0, 500), d.glide);
    F("cutoff", "Cutoff", Range(20, 20000, 0, 0.3f), d.cutoff);
    F("reso", "Reso", Range(0, 1), d.reso);               F("drive", "Drive", Range(0, 1), d.drive);
    F("attack", "Attack", Range(0.001f, 4, 0, 0.35f), d.attack);
    F("decay", "Decay", Range(0.01f, 4, 0, 0.35f), d.decay);
    F("sustain", "Sustain", Range(0, 1), d.sustain);
    F("release", "Release", Range(0.01f, 6, 0, 0.35f), d.release);
    l.add(std::make_unique<APC>(juce::ParameterID{"lfoRate", v}, "LFO Rate", names(divNames(), kNumDivs), d.lfoRate));
    F("lfoDepth", "LFO Depth", Range(0, 1), d.lfoDepth); F("lfoPhase", "LFO Phase", Range(0, 360), d.lfoPhase);
    B("chorus", "Chorus", d.chorus); B("delay", "Delay", d.delay); B("reverb", "Reverb", d.reverb);
    B("dirt", "Dirt", d.dirt);       B("lofi", "Lo-fi", d.lofi);
    F("tone", "Tone", Range(0, 1), d.tone);   F("space", "Space", Range(0, 1), d.space);
    F("movement", "Movement", Range(0, 1), d.movement); F("dirtMacro", "Dirt Macro", Range(0, 1), d.dirtMacro);
    F("volume", "Volume", Range(0, 1), d.volume);
    return l;
}

VelvetProcessor::VelvetProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "VELVET", layout()) {
    loadPreset(juce::jmax(0, library.find("Midnight Glass", "Bell")));
}

velvet::Params VelvetProcessor::readParams() const {
    velvet::Params p;
    auto g = [&](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    p.waveA = (int) g("waveA"); p.waveB = (int) g("waveB"); p.posA = g("posA"); p.posB = g("posB");
    p.detA = g("detA"); p.detB = g("detB"); p.levA = g("levA"); p.levB = g("levB"); p.semiB = g("semiB");
    p.sub = g("sub"); p.noise = g("noise"); p.glide = g("glide");
    p.cutoff = g("cutoff"); p.reso = g("reso"); p.drive = g("drive");
    p.attack = g("attack"); p.decay = g("decay"); p.sustain = g("sustain"); p.release = g("release");
    p.lfoRate = (int) g("lfoRate"); p.lfoDepth = g("lfoDepth"); p.lfoPhase = g("lfoPhase");
    p.chorus = g("chorus") > .5f; p.delay = g("delay") > .5f; p.reverb = g("reverb") > .5f;
    p.dirt = g("dirt") > .5f; p.lofi = g("lofi") > .5f;
    p.tone = g("tone"); p.space = g("space"); p.movement = g("movement"); p.dirtMacro = g("dirtMacro"); p.volume = g("volume");
    return p;
}

void VelvetProcessor::writeParams(const velvet::Params& p) {
    auto s = [&](const char* id, float v) {
        if (auto* prm = apvts.getParameter(id)) prm->setValueNotifyingHost(prm->convertTo0to1(v));
    };
    s("waveA", (float) p.waveA); s("waveB", (float) p.waveB); s("posA", p.posA); s("posB", p.posB);
    s("detA", p.detA); s("detB", p.detB); s("levA", p.levA); s("levB", p.levB); s("semiB", p.semiB);
    s("sub", p.sub); s("noise", p.noise); s("glide", p.glide);
    s("cutoff", p.cutoff); s("reso", p.reso); s("drive", p.drive);
    s("attack", p.attack); s("decay", p.decay); s("sustain", p.sustain); s("release", p.release);
    s("lfoRate", (float) p.lfoRate); s("lfoDepth", p.lfoDepth); s("lfoPhase", p.lfoPhase);
    s("chorus", p.chorus); s("delay", p.delay); s("reverb", p.reverb); s("dirt", p.dirt); s("lofi", p.lofi);
    s("tone", p.tone); s("space", p.space); s("movement", p.movement); s("dirtMacro", p.dirtMacro); s("volume", p.volume);
}

void VelvetProcessor::loadPreset(int index, bool applyParams) {
    if (library.size() == 0) return;
    index = juce::jlimit(0, library.size() - 1, index);
    const auto& e = library.all()[(size_t) index];
    if (applyParams) {
        auto p = e.params;
        p.volume = apvts.getRawParameterValue("volume")->load();   // volume is a global setting, presets keep your level
        writeParams(p);
    }
    apvts.state.setProperty("presetName", e.name, nullptr);
    apvts.state.setProperty("presetCategory", e.category, nullptr);
    apvts.state.setProperty("presetCharacter", e.character, nullptr);
    ++presetSerial;
}

void VelvetProcessor::prepareToPlay(double sr, int) { synth.params = readParams(); synth.prepare(sr); }

void VelvetProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buf.clear();
    const int n = buf.getNumSamples();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);   // on-screen keys in, incoming notes lit up

    synth.params = readParams();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) synth.params.bpm = *bpm;

    float* L = buf.getWritePointer(0);
    float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : buf.getWritePointer(0);
    int pos = 0;
    auto renderTo = [&](int end) { if (end > pos) { synth.render(L + pos, R + pos, end - pos); pos = end; } };
    for (const auto m : midi) {
        renderTo(m.samplePosition);
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) synth.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) synth.noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) synth.allNotesOff();
    }
    renderTo(n);

    float pk = 0.f; for (int i = 0; i < n; ++i) pk = std::max(pk, std::abs(L[i]));
    outLevel.store(outLevel.load() * 0.8f + pk * 0.2f);
}

juce::AudioProcessorEditor* VelvetProcessor::createEditor() { return new VelvetEditor(*this); }

void VelvetProcessor::getStateInformation(juce::MemoryBlock& dest) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}
void VelvetProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) { apvts.replaceState(juce::ValueTree::fromXml(*xml)); ++presetSerial; }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetProcessor(); }
