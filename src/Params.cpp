#include "Params.h"

namespace vocalai
{
using U = Unit;

const std::array<ModuleDef, kNumModules> kModules = {{
    { "tune", "TUNE", 3, {{ { "speed", "Speed", U::Percent, 0, 100, 40 },
                            { "amount", "Amount", U::Percent, 0, 100, 55 },
                            { "humanize", "Humanize", U::Percent, 0, 100, 30 }, {} }} },
    { "eq", "EQ", 4, {{ { "lowcut", "Low cut", U::Hz, 20, 300, 30 },
                        { "mud", "Mud", U::Db, -12, 12, 50 },
                        { "presence", "Presence", U::Db, -12, 12, 58 },
                        { "air", "Air", U::Db, -12, 12, 50 } }} },
    { "deess", "DE-ESS", 3, {{ { "amount", "Amount", U::Percent, 0, 100, 25 },
                              { "freq", "Frequency", U::KHz, 4, 10, 60 },
                              { "range", "Range", U::DbPos, 0, 12, 40 }, {} }} },
    { "comp", "COMP", 4, {{ { "thr", "Threshold", U::Thr, -48, 0, 60 },
                           { "ratio", "Ratio", U::Ratio, 1, 12, 25 },
                           { "attack", "Attack", U::Ms, 0.5f, 100, 30 },
                           { "makeup", "Makeup", U::Gain, 0, 18, 20 } }} },
    { "sat", "SATURATE", 3, {{ { "drive", "Drive", U::Percent, 0, 100, 22 },
                              { "tone", "Tone", U::Percent, 0, 100, 55 },
                              { "mix", "Mix", U::Percent, 0, 100, 60 }, {} }} },
    { "delay", "DELAY", 3, {{ { "time", "Time", U::DelayTime, 0, 3, 100.0f / 3.0f },
                             { "feedback", "Feedback", U::Percent, 0, 80, 28 },
                             { "mix", "Mix", U::Percent, 0, 100, 18 }, {} }} },
    { "verb", "REVERB", 3, {{ { "size", "Size", U::Percent, 0, 100, 45 },
                             { "predelay", "Pre-delay", U::Ms, 0, 150, 20 },
                             { "mix", "Mix", U::Percent, 0, 100, 22 }, {} }} },
}};

const char* const kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

juce::String formatValue (Unit u, float v)
{
    switch (u)
    {
        case U::Percent:   return juce::String (juce::roundToInt (v)) + "%";
        case U::Hz:        return juce::String (juce::roundToInt (v)) + " Hz";
        case U::KHz:       return juce::String (v, 1) + " kHz";
        case U::Db:        return juce::String (v, 1) + " dB";
        case U::DbPos:     return juce::String (v, 1) + " dB";
        case U::Ratio:     return juce::String (v, 1) + ":1";
        case U::Ms:        return (v < 10.0f ? juce::String (v, 1) : juce::String (juce::roundToInt (v))) + " ms";
        case U::Gain:      return "+" + juce::String (v, 1) + " dB";
        case U::Thr:       return juce::String (juce::roundToInt (v)) + " dB";
        case U::DelayTime:
        {
            static const char* t[] = { "1/16", "1/8", "1/4", "1/2" };
            return t[juce::jlimit (0, 3, juce::roundToInt (v))];
        }
    }
    return {};
}

juce::String knobParamId (int m, int k) { return juce::String (kModules[(size_t) m].id) + "_" + kModules[(size_t) m].knobs[(size_t) k].id; }
juce::String onParamId (int m) { return juce::String (kModules[(size_t) m].id) + "_on"; }

const std::vector<PresetDef>& presets()
{
    static const std::vector<PresetDef> p = []
    {
        auto make = [] (const char* name, std::initializer_list<int> on)
        {
            PresetDef d {};
            d.name = name;
            for (int m : on) d.on[(size_t) m] = true;
            return d;
        };
        auto set = [] (PresetDef& d, int m, std::array<float, 4> v) { d.hasPos[(size_t) m] = true; d.pos[(size_t) m] = v; };
        enum { TUNE, EQ, DEESS, COMP, SAT, DELAY, VERB };

        std::vector<PresetDef> r;
        r.push_back (make ("Clean Lead", { TUNE, EQ, COMP }));
        auto trap = make ("Dark Trap", { TUNE, EQ, COMP, SAT, VERB });
        set (trap, TUNE, { 90, 95, 5, 0 }); set (trap, COMP, { 35, 60, 12, 45 }); set (trap, SAT, { 48, 35, 70, 0 });
        r.push_back (trap);
        auto air = make ("Airy", { EQ, DEESS, COMP, VERB });
        set (air, EQ, { 40, 38, 62, 82 }); set (air, VERB, { 70, 35, 34, 0 });
        r.push_back (air);
        auto ph = make ("Phone", { EQ, SAT, COMP });
        set (ph, EQ, { 88, 30, 80, 5 }); set (ph, SAT, { 65, 60, 100, 0 });
        r.push_back (ph);
        return r;
    }();
    return p;
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto& lead = presets()[0];

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));

    for (int m = 0; m < kNumModules; ++m)
    {
        const auto& md = kModules[(size_t) m];
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { onParamId (m), 1 },
                                                                juce::String (md.name) + " On", lead.on[(size_t) m]));
        for (int k = 0; k < md.numKnobs; ++k)
        {
            const auto& kd = md.knobs[(size_t) k];
            const auto unit = kd.unit;
            const float def = kd.lo + kd.defaultPos * 0.01f * (kd.hi - kd.lo);
            juce::NormalisableRange<float> range (kd.lo, kd.hi, unit == U::DelayTime ? 1.0f : 0.0f);
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { knobParamId (m, k), 1 }, juce::String (md.name) + " " + kd.label, range, def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([unit] (float v, int) { return formatValue (unit, v); })));
        }
    }

    juce::StringArray notes;
    for (auto* n : kNoteNames) notes.add (n);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "key", 1 }, "Key", notes, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "scale", 1 }, "Scale",
                                                              juce::StringArray { "major", "minor" }, 1));
    return layout;
}
} // namespace vocalai
