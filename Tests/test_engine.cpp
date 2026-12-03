#include "Engine/Synth.h"
#include <cstdio>
#include <vector>
#include <algorithm>

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)

static std::vector<float> run(velvet::Synth& s, int total, int block) {
    std::vector<float> out(total, 0.f);
    for (int i = 0; i < total; i += block) s.render(out.data() + i, std::min(block, total - i));
    return out;
}

int main() {
    // Pitch: sine A4 should be ~440 Hz (zero crossings)
    {
        velvet::Synth s; s.prepare(48000); s.params.wave = velvet::Wave::Sine; s.params.attack = 0.001f;
        s.noteOn(69, 1.f);
        auto o = run(s, 48000, 480);
        int zc = 0; for (size_t i = 1; i < o.size(); ++i) if (o[i - 1] < 0 && o[i] >= 0) ++zc;
        char m[96]; std::snprintf(m, sizeof m, "A4 pitch ~440 Hz (measured %d)", zc);
        CHECK(std::abs(zc - 440) <= 2, m);
    }
    // No NaN/inf, never above 0 dBFS with 16 saw voices
    {
        velvet::Synth s; s.prepare(44100);
        for (int n = 40; n < 56; ++n) s.noteOn(n, 1.f);
        auto o = run(s, 44100, 64);
        bool bad = false; float pk = 0; for (float x : o) { if (!std::isfinite(x)) bad = true; pk = std::max(pk, std::abs(x)); }
        CHECK(!bad, "no NaN or infinity");
        CHECK(pk <= 1.0f, "peak never above 0 dBFS with 16 voices");
        CHECK(pk > 0.1f, "produces sound");
    }
    // Note off reaches silence
    {
        velvet::Synth s; s.prepare(44100); s.params.release = 0.2f;
        s.noteOn(60, 1.f); run(s, 22050, 128); s.noteOff(60);
        run(s, 44100, 128);
        CHECK(s.activeVoices() == 0, "note off decays to silence");
    }
    // Block size independence
    {
        velvet::Synth a, b; a.prepare(44100); b.prepare(44100);
        a.noteOn(60, .8f); b.noteOn(60, .8f);
        auto x = run(a, 8000, 1), y = run(b, 8000, 3000);
        float d = 0; for (size_t i = 0; i < x.size(); ++i) d = std::max(d, std::abs(x[i] - y[i]));
        CHECK(d < 1e-6f, "output independent of block size");
    }
    std::printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails ? 1 : 0;
}
