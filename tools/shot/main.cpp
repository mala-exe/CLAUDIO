// Offscreen tool: self-test of the processor + PNG screenshots of the editor.
// usage: VocalAIShot <outdir>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <cstdio>

static int failures = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf ("FAIL: %s\n", msg); ++failures; } else std::printf ("ok:   %s\n", msg); } while (0)

static void savePng (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
}

static void selfTest()
{
    VocalAIProcessor p;
    const double sr = 48000;
    const int total = 48000;
    std::vector<float> in ((size_t) total);
    for (int i = 0; i < total; ++i) in[(size_t) i] = 0.5f * std::sin (2.0 * 3.14159265358979 * 440.0 * i / sr);

    for (int bs : { 1, 64, 480, 3000 })
    {
        p.prepareToPlay (sr, bs);
        std::vector<float> out = in;
        juce::MidiBuffer midi;
        for (int pos = 0; pos < total; pos += bs)
        {
            const int n = std::min (bs, total - pos);
            float* ch[2] = { out.data() + pos, out.data() + pos };
            // stereo buffer pointing at the same memory is fine for pass-through (both channels identical)
            juce::AudioBuffer<float> buf (ch, 2, n);
            p.processBlock (buf, midi);
        }
        bool same = true;
        for (int i = 0; i < total; ++i) same = same && out[(size_t) i] == in[(size_t) i];
        CHECK (same, ("passthrough bit-exact, block size " + std::to_string (bs)).c_str());
    }
    const float pk = p.takeOutPeak();
    CHECK (std::abs (pk - 0.5f) < 1e-3f, "OUT meter peak reads 0.5 for a 0.5 sine");
    CHECK (p.takeOutPeak() == 0.0f, "meter resets after read");

    // presets / params
    p.applyPreset (1);
    CHECK (p.isModuleOn (4) && ! p.isModuleOn (2), "preset Dark Trap: SATURATE on, DE-ESS off");
    CHECK (juce::String (p.param ("comp_thr")->getText (p.param ("comp_thr")->getValue(), 0)) == "-31 dB", "comp threshold display = -31 dB at position 35");
    p.pushUndo(); p.applyPreset (2);
    p.undo();
    CHECK (p.isModuleOn (4), "undo restores the previous preset state");
    juce::MemoryBlock mb; p.getStateInformation (mb);
    VocalAIProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    CHECK (q.isModuleOn (4) && q.currentPreset() == 1, "state save/load round trip");
    CHECK (p.getBypassParameter() != nullptr, "host bypass parameter exposed");
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    selfTest();

    const juce::File out (argc > 1 ? argv[1] : ".");
    out.createDirectory();
    auto shot = [&] (const char* name, auto&& setup)
    {
        VocalAIProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
        auto* e = dynamic_cast<VocalAIEditor*> (base.get());
        setup (p, *e);
        auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f);
        savePng (img, out.getChildFile (name));
        std::printf ("wrote %s (%dx%d)\n", name, img.getWidth(), img.getHeight());
    };
    shot ("default.png", [] (VocalAIProcessor&, VocalAIEditor&) {});
    shot ("analyzed.png", [] (VocalAIProcessor& p, VocalAIEditor& e) { e.testShowAnalysis(); p.applyPreset (1); e.testSelectModule (1); });
    shot ("listening.png", [] (VocalAIProcessor&, VocalAIEditor& e) { e.testSelectModule (0); e.testSetListening (true); });
    return failures == 0 ? 0 : 1;
}
