// VELVET engine. Pure C++17, no JUCE. No allocation inside render().
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace velvet {

constexpr double kPi = 3.14159265358979323846;
inline double midiToHz(double note) { return 440.0 * std::pow(2.0, (note - 69.0) / 12.0); }
inline float dbToGain(float db) { return db <= -59.f ? 0.f : std::pow(10.f, db / 20.f); }

enum Wave { Sine, Tri, Saw, Square, Pulse25, Glass, Metal, Tine, Organ, VoxA, VoxO, Air, Reed, Hollow, Digi, kNumWaves };
inline const char* const* waveNames() {
    static const char* n[kNumWaves] = {"Sine", "Tri", "Saw", "Square", "Pulse25", "Glass", "Metal", "Tine",
                                       "Organ", "VoxA", "VoxO", "Air", "Reed", "Hollow", "Digi"};
    return n;
}
inline int waveFromName(const char* s) {
    for (int i = 0; i < kNumWaves; ++i) if (std::string(waveNames()[i]) == s) return i;
    return -1;
}

// LFO rate divisions, in beats per cycle
constexpr int kNumDivs = 8;
inline const char* const* divNames() {
    static const char* n[kNumDivs] = {"4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32"};
    return n;
}
inline double divBeats(int i) { static const double b[kNumDivs] = {16, 8, 4, 2, 1, .5, .25, .125}; return b[std::clamp(i, 0, kNumDivs - 1)]; }

struct Params {
    int waveA = Saw, waveB = Sine;
    float posA = 41, posB = 60;            // wavetable position (stored, not audible yet)
    float detA = 12, detB = 7;             // cents
    float levA = -3, levB = -9;            // dB
    float semiB = 0;                       // semitones
    float sub = -12, noise = -30;          // dB, <= -59 is off
    float glide = 0;                       // ms (stored, not audible yet)
    float cutoff = 2400, reso = 0.35f, drive = 0.2f;
    float attack = 0.004f, decay = 0.9f, sustain = 0.6f, release = 1.8f;
    int lfoRate = 4; float lfoDepth = 0.3f, lfoPhase = 0;
    bool chorus = true, delay = false, reverb = true, dirt = false, lofi = false;
    float tone = 0.5f, space = 0.45f, movement = 0.3f, dirtMacro = 0.2f;   // PLAY macros
    float volume = 0.7f;
    double bpm = 120.0;
};

// ---------------------------------------------------------------- wavetables
class WaveTables {
public:
    static constexpr int N = 2048, kLevels = 10;
    void build(double sr) {
        data_.assign((size_t)kNumWaves * kLevels * (N + 1), 0.f);
        std::vector<float> sn(N);
        for (int i = 0; i < N; ++i) sn[i] = (float)std::sin(2.0 * kPi * i / N);
        for (int w = 0; w < kNumWaves; ++w)
            for (int l = 0; l < kLevels; ++l) {
                float* t = &data_[((size_t)w * kLevels + l) * (N + 1)];
                const double fTop = 16.35 * std::pow(2.0, l + 1), fMid = 16.35 * std::pow(2.0, l + .5);
                const int maxH = std::clamp((int)(0.5 * sr * 0.92 / fTop), 1, N / 2 - 1);
                if (w == Digi) {
                    for (int i = 0; i < N; ++i) {
                        double x2 = std::floor(i / (double)N * 16) / 16;
                        t[i] = (float)(std::sin(2 * kPi * x2) + .3 * (2 * x2 - 1) + .3 * (std::sin(6 * kPi * x2) >= 0 ? 1 : -1));
                    }
                } else {
                    const int hmax = (w == Sine || w == Glass || w == Metal || w == Air) ? 1 : (w == Tine ? 5 : maxH);
                    for (int h = 1; h <= std::min(hmax, maxH); ++h) {
                        float a = amp(w, h, fMid);
                        if (std::abs(a) < 1e-4f) continue;
                        for (int i = 0; i < N; ++i) t[i] += a * sn[(h * i) & (N - 1)];
                    }
                }
                float mean = 0, pk = 1e-9f;
                for (int i = 0; i < N; ++i) mean += t[i];
                mean /= N;
                for (int i = 0; i < N; ++i) { t[i] -= mean; pk = std::max(pk, std::abs(t[i])); }
                for (int i = 0; i < N; ++i) t[i] /= pk;
                t[N] = t[0];
            }
    }
    float read(int wave, double freq, double phase) const {
        const int l = std::clamp((int)std::log2(std::max(freq, 16.35) / 16.35), 0, kLevels - 1);
        const float* t = &data_[((size_t)wave * kLevels + l) * (N + 1)];
        const double p = phase * N; const int i = (int)p; const float f = (float)(p - i);
        return t[i & (N - 1)] * (1 - f) + t[(i & (N - 1)) + 1] * f;
    }
    float preview(int wave, double phase) const { return read(wave, 262.0, phase); }
    bool ready() const { return !data_.empty(); }
private:
    static float amp(int w, int h, double f) {
        const bool odd = h % 2 == 1; const double H = h;
        switch (w) {
        case Sine: return h == 1 ? 1.f : 0.f;
        case Tri: return odd ? (float)((h % 4 == 1 ? 1 : -1) / (H * H)) : 0.f;
        case Saw: return (float)(1 / H);
        case Square: return odd ? (float)(1 / H) : 0.f;
        case Pulse25: return (float)(std::abs(std::sin(kPi * H * .25)) / H);
        case Hollow: return odd ? (float)(1 / std::pow(H, 1.4)) : 0.f;
        case Reed: return (float)((1 / std::pow(H, .9)) * (.4 + std::exp(-std::pow((H - 5) / 3.0, 2))));
        case Organ: return (h == 1 || h == 2 || h == 3 || h == 4 || h == 6 || h == 8) ? (float)(1 / std::sqrt(H)) : 0.f;
        case Tine: { static const float v[5] = {1, .35f, .12f, .08f, .03f}; return v[h - 1]; }
        case VoxA: case VoxO: {
            const double fc[3] = {w == VoxA ? 750. : 420., w == VoxA ? 1150. : 800., w == VoxA ? 2700. : 2500.};
            const double g[3] = {1.0, w == VoxA ? .7 : .55, w == VoxA ? .3 : .12};
            double a = .25 / std::pow(H, 1.6);
            for (int k = 0; k < 3; ++k) a += g[k] * std::exp(-std::pow((H * f - fc[k]) / 140.0, 2));
            return (float)a;
        }
        default: return (float)(1 / H);
        }
    }
    std::vector<float> data_;
};

// ---------------------------------------------------------------- voice
struct Frame { float cutoff, reso, drive, levA, levB, sub, noise, lfo, lfoDepth; };

class Voice {
public:
    void noteOn(int note, float vel, double sr) {
        note_ = note; vel_ = vel; sr_ = sr; freq_ = midiToHz(note);
        stage_ = Stage::Attack; active_ = true; ic1_ = ic2_ = 0; coefCount_ = 0;
        phA_ = phB_ = phS_ = 0.0;
    }
    void noteOff() { if (active_ && stage_ != Stage::Release) stage_ = Stage::Release; }
    bool active() const { return active_; }
    bool releasing() const { return active_ && stage_ == Stage::Release; }
    int note() const { return note_; }
    uint64_t age = 0;

    float next(const Params& p, const Frame& f, const WaveTables& wt, uint32_t& rng) {
        if (!active_) return 0.f;
        const double dt = 1.0 / sr_;
        switch (stage_) {
        case Stage::Attack:
            env_ += (float)(dt / std::max(0.0005f, p.attack));
            if (env_ >= 1.f) { env_ = 1.f; stage_ = Stage::Decay; }
            break;
        case Stage::Decay:
            env_ -= (float)(dt / std::max(0.001f, p.decay)) * (1.f - p.sustain);
            if (env_ <= p.sustain) { env_ = p.sustain; stage_ = Stage::Sustain; }
            break;
        case Stage::Sustain:
            env_ = p.sustain;
            if (env_ < 0.0001f) { active_ = false; env_ = 0; return 0.f; }
            break;
        case Stage::Release:
            env_ *= (float)std::exp(-dt * 6.9 / std::max(0.005f, p.release));
            if (env_ < 0.0001f) { env_ = 0.f; active_ = false; return 0.f; }
            break;
        }
        const double fA = freq_ * std::pow(2.0, p.detA / 1200.0);
        const double fB = freq_ * std::pow(2.0, (p.semiB + (-p.detB) / 100.0) / 12.0);
        float s = 0.f;
        if (f.levA > 0) s += f.levA * osc(p.waveA, phA_, fA, wt, rng);
        if (f.levB > 0) s += f.levB * osc(p.waveB, phB_, fB, wt, rng);
        if (f.sub > 0) s += f.sub * (float)std::sin(2 * kPi * phS_);
        if (f.noise > 0) s += f.noise * noise(rng);
        phA_ += fA * dt; phA_ -= std::floor(phA_);
        phB_ += fB * dt; phB_ -= std::floor(phB_);
        phS_ += 0.5 * freq_ * dt; phS_ -= std::floor(phS_);

        // filter: cutoff with velocity and LFO, TPT state variable low-pass
        if (coefCount_-- <= 0) {
            coefCount_ = 7;
            double fc = f.cutoff * std::pow(2.0, f.lfo * f.lfoDepth * 2.0 + (vel_ - 0.7) * 1.0);
            fc = std::clamp(fc, 20.0, sr_ * 0.45);
            const double g = std::tan(kPi * fc / sr_), k = 1.0 / (0.55 + f.reso * 8.0);
            a1_ = (float)(1.0 / (1.0 + g * (g + k))); a2_ = (float)(g * a1_); a3_ = (float)(g * a2_); k_ = (float)k;
        }
        const float x = std::tanh(s * (1.f + f.drive * 4.f));
        const float v3 = x - ic2_, v1 = a1_ * ic1_ + a2_ * v3, v2 = ic2_ + a2_ * ic1_ + a3_ * v3;
        ic1_ = 2 * v1 - ic1_; ic2_ = 2 * v2 - ic2_;
        return v2 * env_ * (0.4f + 0.6f * vel_);
    }

private:
    enum class Stage { Attack, Decay, Sustain, Release };
    static float noise(uint32_t& r) { r = r * 1664525u + 1013904223u; return ((r >> 8) * (1.f / 8388608.f)) - 1.f; }
    float osc(int w, double ph, double fr, const WaveTables& wt, uint32_t& rng) {
        if (w == Glass || w == Metal) {
            static const float gr[4] = {1, 2.76f, 5.40f, 8.93f}, ga[4] = {1, .45f, .22f, .1f};
            static const float mr[5] = {1, 1.41f, 3.51f, 4.77f, 7.13f}, ma[5] = {1, .5f, .45f, .25f, .15f};
            float y = 0; const int n = w == Glass ? 4 : 5;
            for (int i = 0; i < n; ++i) {
                const float r = w == Glass ? gr[i] : mr[i], a = w == Glass ? ga[i] : ma[i];
                if (fr * r < 18000.0) y += a * (float)std::sin(2 * kPi * ph * r);
            }
            return y / 1.8f;
        }
        if (w == Air) { airLp_ += 0.25f * (noise(rng) - airLp_); return 0.6f * (float)std::sin(2 * kPi * ph) + 0.8f * airLp_; }
        return wt.read(w, fr, ph);
    }
    Stage stage_ = Stage::Release;
    bool active_ = false;
    int note_ = 0, coefCount_ = 0;
    float vel_ = 0.f, env_ = 0.f, ic1_ = 0, ic2_ = 0, a1_ = 0, a2_ = 0, a3_ = 0, k_ = 1, airLp_ = 0;
    double sr_ = 44100.0, freq_ = 440.0, phA_ = 0, phB_ = 0, phS_ = 0;
};

// ---------------------------------------------------------------- effects
class Effects {
public:
    void prepare(double sr) {
        sr_ = sr;
        const double sc = sr / 44100.0;
        static const int ct[4] = {1116, 1188, 1277, 1356}, at[2] = {556, 441};
        for (int c = 0; c < 2; ++c) {
            for (int i = 0; i < 4; ++i) { comb_[c][i].assign((size_t)((ct[i] + c * 23) * sc), 0.f); combPos_[c][i] = 0; combLp_[c][i] = 0; }
            for (int i = 0; i < 2; ++i) { ap_[c][i].assign((size_t)(at[i] * sc), 0.f); apPos_[c][i] = 0; }
            chorus_[c].assign(4096, 0.f);
            dly_[c].assign((size_t)(sr * 3.0), 0.f);
        }
        chPos_ = dPos_ = 0; lfo1_ = 0; lfo2_ = 0.3; lp1_[0] = lp1_[1] = lp2_[0] = lp2_[1] = 0;
        mDirt_ = mLofi_ = mChorus_ = mDelay_ = mRev_ = 0;
    }
    void process(float& l, float& r, const Params& p) {
        const float sm = 0.002f;
        auto ramp = [&](float& m, float target) { m += sm * (target - m); };
        ramp(mDirt_, p.dirt ? 1.f : 0.f); ramp(mLofi_, p.lofi ? 1.f : 0.f);
        ramp(mChorus_, p.chorus ? 1.f : 0.f); ramp(mDelay_, p.delay ? 1.f : 0.f); ramp(mRev_, p.reverb ? 1.f : 0.f);
        float* ch[2] = {&l, &r};
        // dirt + lo-fi
        for (int c = 0; c < 2; ++c) {
            float x = *ch[c];
            if (mDirt_ > 1e-4f) { const float y = std::tanh(2.6f * x) / std::tanh(2.6f); x += mDirt_ * (y - x); }
            if (mLofi_ > 1e-4f) {
                lp1_[c] += lpK() * (x - lp1_[c]); lp2_[c] += lpK() * (lp1_[c] - lp2_[c]);
                const float y = std::round(lp2_[c] * 900.f) / 900.f;
                x += mLofi_ * (y - x);
            }
            *ch[c] = x;
        }
        // chorus
        {
            const float depth = 0.3f + p.movement;                    // MOVEMENT macro deepens chorus
            lfo1_ += 0.8 / sr_; lfo2_ += 0.63 / sr_; if (lfo1_ > 1) lfo1_ -= 1; if (lfo2_ > 1) lfo2_ -= 1;
            const double d1 = (0.015 + depth * 0.004 * std::sin(2 * kPi * lfo1_)) * sr_;
            const double d2 = (0.019 + depth * 0.0045 * std::sin(2 * kPi * lfo2_ + 2.1)) * sr_;
            const size_t M = chorus_[0].size();
            chorus_[0][chPos_] = l; chorus_[1][chPos_] = r;
            const float cl = tap(chorus_[0], chPos_, d1), cr = tap(chorus_[1], chPos_, d2);
            chPos_ = (chPos_ + 1) % M;
            l += mChorus_ * (0.5f * cl - 0.25f * l); r += mChorus_ * (0.5f * cr - 0.25f * r);
        }
        // ping-pong delay (dotted 1/8), amount from SPACE
        {
            const size_t M = dly_[0].size();
            size_t dl = (size_t)std::clamp(sr_ * 60.0 / std::max(30.0, p.bpm) * 0.75, 100.0, (double)M - 2);
            const size_t rp = (dPos_ + M - dl) % M;
            const float oL = dly_[0][rp], oR = dly_[1][rp], in = 0.5f * (l + r);
            dly_[0][dPos_] = in + oR * 0.45f; dly_[1][dPos_] = oL * 0.45f;
            dPos_ = (dPos_ + 1) % M;
            const float w = mDelay_ * p.space * 0.7f;
            l += w * oL; r += w * oR;
        }
        // reverb (Freeverb style), amount from SPACE
        {
            const float in = (l + r) * 0.5f * 0.35f; float wl = 0, wr = 0;
            for (int c = 0; c < 2; ++c) {
                float acc = 0;
                for (int i = 0; i < 4; ++i) {
                    auto& b = comb_[c][i]; size_t& pos = combPos_[c][i];
                    const float o = b[pos];
                    combLp_[c][i] = o * 0.7f + combLp_[c][i] * 0.3f;
                    b[pos] = in + combLp_[c][i] * 0.84f; pos = (pos + 1) % b.size(); acc += o;
                }
                for (int i = 0; i < 2; ++i) {
                    auto& b = ap_[c][i]; size_t& pos = apPos_[c][i];
                    const float bo = b[pos]; const float o = -acc + bo; b[pos] = acc + bo * 0.5f; pos = (pos + 1) % b.size(); acc = o;
                }
                (c ? wr : wl) = acc;
            }
            const float w = mRev_ * p.space * 0.9f;
            l += w * wl; r += w * wr;
        }
    }
private:
    float lpK() const { return (float)(1.0 - std::exp(-2 * kPi * 4800.0 / sr_)); }
    static float tap(const std::vector<float>& b, size_t pos, double d) {
        const size_t M = b.size(); double rp = (double)pos - d; while (rp < 0) rp += M;
        const size_t i = (size_t)rp; const float f = (float)(rp - i);
        return b[i % M] * (1 - f) + b[(i + 1) % M] * f;
    }
    double sr_ = 44100;
    std::vector<float> comb_[2][4], ap_[2][2], chorus_[2], dly_[2];
    size_t combPos_[2][4] = {}, apPos_[2][2] = {}, chPos_ = 0, dPos_ = 0;
    float combLp_[2][4] = {}, lp1_[2] = {}, lp2_[2] = {};
    double lfo1_ = 0, lfo2_ = 0;
    float mDirt_ = 0, mLofi_ = 0, mChorus_ = 0, mDelay_ = 0, mRev_ = 0;
};

// ---------------------------------------------------------------- synth
class Synth {
public:
    static constexpr int kVoices = 16;
    Params params;

    void prepare(double sr) {
        sr_ = sr; wt_.build(sr); fx_.prepare(sr);
        for (auto& v : voices_) v = Voice();
        const Params& p = params; sCut_ = std::log(effCutoff(p)); sReso_ = p.reso; sDrive_ = effDrive(p);
        sLevA_ = dbToGain(p.levA); sLevB_ = dbToGain(p.levB); sSub_ = dbToGain(p.sub); sNoise_ = dbToGain(p.noise); sVol_ = p.volume;
    }
    void noteOn(int note, float vel) {
        if (activeVoices() == 0) lfoPhase_ = params.lfoPhase / 360.0;
        Voice* v = nullptr;
        for (auto& c : voices_) if (!c.active()) { v = &c; break; }
        if (!v) {
            for (auto& c : voices_) if (c.releasing() && (!v || c.age < v->age)) v = &c;
            if (!v) for (auto& c : voices_) if (!v || c.age < v->age) v = &c;
        }
        v->age = ++counter_; v->noteOn(note, vel, sr_);
    }
    void noteOff(int note) { for (auto& v : voices_) if (v.active() && !v.releasing() && v.note() == note) v.noteOff(); }
    void allNotesOff() { for (auto& v : voices_) v.noteOff(); }
    int activeVoices() const { int c = 0; for (auto& v : voices_) c += v.active(); return c; }

    // Writes (adds) stereo into L/R.
    void render(float* L, float* R, int n) {
        const Params& p = params;
        const float k = 0.003f;
        const float tCut = std::log(effCutoff(p)), tRes = p.reso, tDr = effDrive(p);
        const float tA = dbToGain(p.levA), tB = dbToGain(p.levB), tS = dbToGain(p.sub), tN = dbToGain(p.noise) * 0.5f, tV = p.volume;
        const double lfoInc = std::max(0.01, p.bpm / 60.0 / divBeats(p.lfoRate)) / sr_;
        const float depth = std::clamp(p.lfoDepth + p.movement * 0.5f - 0.15f, 0.f, 1.f);
        Frame f{};
        for (int i = 0; i < n; ++i) {
            sCut_ += k * (tCut - sCut_); sReso_ += k * (tRes - sReso_); sDrive_ += k * (tDr - sDrive_);
            sLevA_ += k * (tA - sLevA_); sLevB_ += k * (tB - sLevB_); sSub_ += k * (tS - sSub_); sNoise_ += k * (tN - sNoise_); sVol_ += k * (tV - sVol_);
            lfoPhase_ += lfoInc; lfoPhase_ -= std::floor(lfoPhase_);
            f = {std::exp(sCut_), sReso_, sDrive_, sLevA_, sLevB_, sSub_, sNoise_, (float)std::sin(2 * kPi * lfoPhase_), depth};
            float s = 0.f;
            for (auto& v : voices_) s += v.next(p, f, wt_, rng_);
            s *= 0.3f * sVol_;
            float l = s, r = s;
            fx_.process(l, r, p);
            L[i] += std::tanh(l); R[i] += std::tanh(r);
        }
    }
    const WaveTables& tables() const { return wt_; }

private:
    static float effCutoff(const Params& p) { return std::clamp(p.cutoff * std::pow(2.f, (p.tone - 0.5f) * 4.f), 20.f, 20000.f); }
    static float effDrive(const Params& p) { return std::clamp(p.drive + (p.dirtMacro - 0.2f) * 0.8f, 0.f, 1.f); }
    std::array<Voice, kVoices> voices_;
    WaveTables wt_; Effects fx_;
    double sr_ = 44100.0, lfoPhase_ = 0;
    uint64_t counter_ = 0; uint32_t rng_ = 12345;
    float sCut_ = 7.f, sReso_ = 0, sDrive_ = 0, sLevA_ = 0, sLevB_ = 0, sSub_ = 0, sNoise_ = 0, sVol_ = 0;
};

} // namespace velvet
