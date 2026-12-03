#include "Engine/Synth.h"
#include "Engine/Preset.h"
#include <cstdio>
#include <vector>
#include <algorithm>

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)

struct Out { std::vector<float> l, r; };
static Out run(velvet::Synth& s, int total, int block) {
    Out o{std::vector<float>(total, 0.f), std::vector<float>(total, 0.f)};
    for (int i = 0; i < total; i += block) s.render(o.l.data() + i, o.r.data() + i, std::min(block, total - i));
    return o;
}
static velvet::Params clean() {
    velvet::Params p; p.waveA = velvet::Sine; p.levA = 0; p.levB = -60; p.sub = -60; p.noise = -60; p.detA = 0;
    p.cutoff = 20000; p.reso = 0; p.drive = 0; p.attack = 0.001f; p.sustain = 1; p.tone = .5f; p.dirtMacro = .2f;
    p.chorus = p.reverb = p.delay = p.dirt = p.lofi = false; p.lfoDepth = 0; p.movement = .15f; p.volume = 1; return p;
}

int main() {
    using namespace velvet;
    for (double sr : {44100.0, 48000.0, 96000.0}) {
        Synth s; s.params = clean(); s.prepare(sr); s.noteOn(69, 1.f);
        auto o = run(s, (int)sr, 480);
        int zc = 0; for (size_t i = (size_t)(sr * .1) + 1; i < o.l.size(); ++i) if (o.l[i - 1] < 0 && o.l[i] >= 0) ++zc;
        const double hz = zc / 0.9; char m[96]; std::snprintf(m, sizeof m, "A4 pitch at %.0f Hz (measured %.1f)", sr, hz);
        CHECK(std::abs(hz - 440) < 4, m);
    }
    { // extreme parameters: no NaN, filter stable at max resonance, peak under 0 dBFS
        Synth s; s.params = clean(); s.params.reso = 1; s.params.cutoff = 20; s.params.drive = 1; s.params.waveA = Saw;
        s.params.chorus = s.params.delay = s.params.reverb = s.params.dirt = s.params.lofi = true; s.params.space = 1;
        s.prepare(44100);
        for (int n = 30; n < 46; ++n) s.noteOn(n, 1.f);
        auto o = run(s, 44100, 64); bool bad = false; float pk = 0;
        for (size_t i = 0; i < o.l.size(); ++i) { if (!std::isfinite(o.l[i]) || !std::isfinite(o.r[i])) bad = true; pk = std::max({pk, std::abs(o.l[i]), std::abs(o.r[i])}); }
        CHECK(!bad, "no NaN or infinity at extreme settings");
        CHECK(pk <= 1.0f, "peak never above 0 dBFS at extreme settings");
        s.params.cutoff = 20000; s.params.lfoDepth = 1; run(s, 4000, 64);
        o = run(s, 20000, 128); bad = false; for (float x : o.l) if (!std::isfinite(x)) bad = true;
        CHECK(!bad, "stable when cutoff jumps");
    }
    { // note off reaches silence
        Synth s; s.params = clean(); s.params.release = 0.2f; s.prepare(44100);
        s.noteOn(60, 1.f); run(s, 22050, 128); s.noteOff(60); run(s, 44100, 128);
        CHECK(s.activeVoices() == 0, "note off decays to silence");
    }
    { // block-size independence
        Params p = clean(); p.waveA = Saw; p.cutoff = 3000; p.chorus = p.reverb = true; p.lfoDepth = .5f;
        Synth a, b; a.params = b.params = p; a.prepare(44100); b.prepare(44100);
        a.noteOn(60, .8f); b.noteOn(60, .8f);
        auto x = run(a, 8000, 1), y = run(b, 8000, 3000);
        float d = 0; for (size_t i = 0; i < x.l.size(); ++i) d = std::max(d, std::abs(x.l[i] - y.l[i]));
        CHECK(d < 1e-5f, "output independent of block size (1 vs 3000)");
    }
    { // all factory presets: sound, finite, under 0 dBFS with 8 notes
        int silent = 0, over = 0, nan = 0;
        for (int i = 0; i < kNumFactory; ++i) {
            Synth s; s.params = paramsFromRow(kFactory[i]); s.prepare(44100);
            const int base = std::string(kFactory[i].category) == "808" ? 36 : 60;
            for (int k = 0; k < 8; ++k) s.noteOn(base + k * 3, 1.f);
            auto o = run(s, 44100, 256); float pk = 0;
            for (size_t j = 0; j < o.l.size(); ++j) { if (!std::isfinite(o.l[j])) ++nan; pk = std::max({pk, std::abs(o.l[j]), std::abs(o.r[j])}); }
            if (pk < 0.01f) { ++silent; std::printf("  silent: %s\n", kFactory[i].name); }
            if (pk > 1.0f) ++over;
        }
        char m[96]; std::snprintf(m, sizeof m, "%d factory presets: silent=%d over0dB=%d nan=%d", kNumFactory, silent, over, nan);
        CHECK(kNumFactory >= 300 && silent == 0 && over == 0 && nan == 0, m);
    }
    std::printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails ? 1 : 0;
}
