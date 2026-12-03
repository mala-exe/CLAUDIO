// Turns a factory table row into engine Params. Provisional rules (not yet tuned by ear).
#pragma once
#include <cstring>
#include <string>
#include "Engine/Synth.h"
#include "Plugin/PresetData.h"

namespace velvet {
inline Params paramsFromRow(const PresetRow& r) {
    Params p;
    const std::string cat = r.category;
    int a = waveFromName(r.oscA); p.waveA = a < 0 ? Sine : a;
    int b = waveFromName(r.oscB);
    p.waveB = b < 0 ? Sine : b;
    p.levB = b < 0 ? -60.f : (cat == "808" ? -9.f : -6.f);
    p.semiB = (float)r.semitonesB;
    p.levA = -3.f; p.detA = 6; p.detB = 5;
    const bool perc = cat == "Bell" || cat == "Pluck" || cat == "808" || std::string(r.name) == "Pizzico" || std::string(r.name) == "Vox Pluck";
    p.cutoff = r.cutoffHz; p.reso = 0.15f; p.drive = 0.1f;
    p.attack = std::max(0.001f, r.attack); p.release = r.release;
    if (perc) { p.sustain = 0.f; p.decay = std::max(0.08f, r.release * 0.6f); }
    else {
        p.sustain = cat == "Keys" ? 0.4f : 0.85f; p.decay = 0.5f;
    }
    if (cat == "808") { p.sub = -6.f; p.waveA = Sine; p.levA = -1.f; p.cutoff = std::max(300.f, r.cutoffHz); }
    else p.sub = -60.f;
    p.noise = (cat == "Flute") ? -36.f : -60.f;
    p.chorus = std::strchr(r.effects, 'C'); p.delay = std::strchr(r.effects, 'D'); p.reverb = std::strchr(r.effects, 'R');
    p.dirt = std::strchr(r.effects, 'X'); p.lofi = std::strchr(r.effects, 'L');
    p.lfoDepth = (cat == "Pad" || cat == "Strings") ? 0.15f : 0.f; p.lfoRate = 3;
    p.tone = 0.5f; p.space = 0.45f; p.movement = 0.3f; p.dirtMacro = 0.2f; p.volume = 0.7f;
    return p;
}
}
