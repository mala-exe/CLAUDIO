// VELVET engine, phase 1: minimal polyphonic synth (1 oscillator + ADSR).
// Pure C++17, no JUCE. No allocation in process().
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace velvet {

constexpr double kPi = 3.14159265358979323846;

inline double midiToHz(double note) { return 440.0 * std::pow(2.0, (note - 69.0) / 12.0); }

enum class Wave { Sine = 0, Saw = 1 };

struct Params {
    Wave wave = Wave::Saw;
    float attack = 0.005f;   // seconds
    float decay = 0.3f;
    float sustain = 0.6f;    // 0..1
    float release = 0.4f;
    float volume = 0.7f;     // 0..1
};

class Voice {
public:
    void noteOn(int note, float vel, double sr) {
        note_ = note; vel_ = vel; sr_ = sr;
        inc_ = midiToHz(note) / sr;
        stage_ = Stage::Attack; active_ = true;
        if (level_ < 0.0001f) phase_ = 0.0;
    }
    void noteOff() { if (active_ && stage_ != Stage::Release) stage_ = Stage::Release; }
    bool active() const { return active_; }
    bool releasing() const { return active_ && stage_ == Stage::Release; }
    int note() const { return note_; }
    uint64_t age = 0;

    float next(const Params& p) {
        if (!active_) return 0.f;
        const double dt = 1.0 / sr_;
        switch (stage_) {
        case Stage::Attack:
            level_ += (float)(dt / std::max(0.0005f, p.attack));
            if (level_ >= 1.f) { level_ = 1.f; stage_ = Stage::Decay; }
            break;
        case Stage::Decay:
            level_ -= (float)(dt / std::max(0.001f, p.decay)) * (1.f - p.sustain);
            if (level_ <= p.sustain) { level_ = p.sustain; stage_ = Stage::Sustain; }
            break;
        case Stage::Sustain: level_ = p.sustain; break;
        case Stage::Release:
            level_ *= (float)std::exp(-dt * 6.9 / std::max(0.005f, p.release)); // ~ -60 dB over release
            if (level_ < 0.0001f) { level_ = 0.f; active_ = false; return 0.f; }
            break;
        }
        float s;
        if (p.wave == Wave::Sine) s = (float)std::sin(2.0 * kPi * phase_);
        else s = (float)(2.0 * phase_ - 1.0) - polyBlep(phase_, inc_);
        phase_ += inc_; if (phase_ >= 1.0) phase_ -= 1.0;
        return s * level_ * vel_;
    }

private:
    enum class Stage { Attack, Decay, Sustain, Release };
    static double polyBlep(double t, double dt) {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }
    Stage stage_ = Stage::Release;
    bool active_ = false;
    int note_ = 0;
    float vel_ = 0.f, level_ = 0.f;
    double sr_ = 44100.0, phase_ = 0.0, inc_ = 0.0;
};

class Synth {
public:
    static constexpr int kVoices = 16;
    void prepare(double sr) { sr_ = sr; for (auto& v : voices_) v = Voice(); }
    Params params;

    void noteOn(int note, float vel) {
        Voice* v = nullptr;
        for (auto& c : voices_) if (!c.active()) { v = &c; break; }
        if (!v) { // steal oldest releasing voice, else oldest overall
            for (auto& c : voices_) if (c.releasing() && (!v || c.age < v->age)) v = &c;
            if (!v) for (auto& c : voices_) if (!v || c.age < v->age) v = &c;
        }
        v->age = ++counter_;
        v->noteOn(note, vel, sr_);
    }
    void noteOff(int note) {
        for (auto& v : voices_) if (v.active() && !v.releasing() && v.note() == note) v.noteOff();
    }
    void allNotesOff() { for (auto& v : voices_) v.noteOff(); }

    // Adds mono signal into out (does not clear it).
    void render(float* out, int n) {
        for (int i = 0; i < n; ++i) {
            float s = 0.f;
            for (auto& v : voices_) s += v.next(params);
            out[i] += softClip(s * params.volume * 0.35f);
        }
    }
    int activeVoices() const { int c = 0; for (auto& v : voices_) c += v.active(); return c; }

private:
    static float softClip(float x) { return std::tanh(x); }
    std::array<Voice, kVoices> voices_;
    double sr_ = 44100.0;
    uint64_t counter_ = 0;
};

} // namespace velvet
