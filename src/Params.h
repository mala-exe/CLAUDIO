#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>

namespace vocalai
{
enum class Unit { Percent, Hz, KHz, Db, DbPos, Ratio, Ms, Gain, Thr, DelayTime };

struct KnobDef
{
    const char* id;
    const char* label;
    Unit unit;
    float lo, hi;
    float defaultPos; // 0..100 position inside the range (same scale as the mockup)
};

struct ModuleDef
{
    const char* id;
    const char* name;
    int numKnobs;
    std::array<KnobDef, 4> knobs;
};

constexpr int kNumModules = 7;
extern const std::array<ModuleDef, kNumModules> kModules;

juce::String formatValue (Unit u, float v);
juce::String knobParamId (int module, int knob);
juce::String onParamId (int module);

struct PresetDef
{
    const char* name;
    std::array<bool, kNumModules> on;
    std::array<bool, kNumModules> hasPos;
    std::array<std::array<float, 4>, kNumModules> pos; // 0..100
};
const std::vector<PresetDef>& presets();

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

extern const char* const kNoteNames[12];
} // namespace vocalai
