// Plugin-level checks + screenshots of the three pages (scale 2). Linux/CI only.
#include <juce_gui_basics/juce_gui_basics.h>
#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

static int fails = 0;
static void check(bool c, const juce::String& m) { std::printf("%s %s\n", c ? "ok:  " : "FAIL:", m.toRawUTF8()); if (!c) ++fails; }

static bool sameParams(const velvet::Params& a, const velvet::Params& b) {
    auto f = [](float x, float y) { return std::abs(x - y) < 1e-4f * (1 + std::abs(x)); };
    return a.waveA == b.waveA && a.waveB == b.waveB && a.lfoRate == b.lfoRate && f(a.cutoff, b.cutoff) && f(a.reso, b.reso) && f(a.drive, b.drive)
        && f(a.attack, b.attack) && f(a.decay, b.decay) && f(a.sustain, b.sustain) && f(a.release, b.release) && f(a.levA, b.levA) && f(a.levB, b.levB)
        && f(a.detA, b.detA) && f(a.detB, b.detB) && f(a.semiB, b.semiB) && f(a.sub, b.sub) && f(a.noise, b.noise) && f(a.lfoDepth, b.lfoDepth)
        && f(a.tone, b.tone) && f(a.space, b.space) && a.chorus == b.chorus && a.delay == b.delay && a.reverb == b.reverb && a.dirt == b.dirt && a.lofi == b.lofi;
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out(argc > 1 ? argv[1] : "snap");
    out.createDirectory();
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("velvet_test_root");
    root.deleteRecursively();
    PresetLibrary::setRootForTests(root);

    { // library and files
        PresetLibrary lib;
        check(lib.size() == velvet::kNumFactory && lib.problems().isEmpty(), "missing VELVET folder: factory sounds only, no errors (" + juce::String(lib.size()) + ")");
        auto p = lib.all()[10].params; p.cutoff = 1234.5f; p.reso = .77f; p.waveA = velvet::Metal; p.delay = true; p.semiB = -7;
        juce::File w; check(lib.saveUser("My Bell", "Mine", "test", p, w).wasOk(), "SAVE writes a file");
        lib.rescan(); const int i = lib.find("My Bell", "Mine");
        check(i >= 0 && sameParams(lib.all()[(size_t) i].params, p), "saved sound reloads identical");
        // v1 file from the Python generator
        auto tmp = root.getChildFile("in"); tmp.createDirectory();
        tmp.getChildFile("Old.velvet").replaceWithText(R"({"formatVersion":1,"name":"Midnight Glass Old","category":"Bell","oscA":"Glass","oscB":"Sine","semitonesB":0,"cutoffHz":5000,"attack":0.001,"release":2.2,"effects":"RD","character":"vetro scuro","rootMidiNote":60})");
        juce::StringArray rep; check(lib.importFile(tmp.getChildFile("Old.velvet"), rep) == 1, "import v1 .velvet");
        tmp.getChildFile("Broken.velvet").replaceWithText("{ this is not json");
        check(lib.importFile(tmp.getChildFile("Broken.velvet"), rep) == 0, "broken file refused on import");
        PresetLibrary::userDir().getChildFile("Mine").getChildFile("Broken2.velvet").replaceWithText("[1,2");
        lib.rescan(); check(lib.problems().size() == 1, "broken file in folder is reported, not fatal");
        const int o = lib.find("Midnight Glass Old", "Bell");
        check(o >= 0 && lib.all()[(size_t) o].character == "dark glass", "v1 character translated to English");
        // zip bank, with one malicious path
        juce::ZipFile::Builder zb;
        auto good = tmp.getChildFile("good.velvet"); good.replaceWithText(PresetLibrary::toJson(lib.all()[0]).replace("Late Night Tine", "Zip Tine").replace("\"Keys\"", "\"Zip Cat\""));
        zb.addFile(good, 6, "presets/Zip Cat/Zip Tine.velvet");
        zb.addFile(good, 6, "../../evil.velvet");
        auto zipF = tmp.getChildFile("Bank One.zip"); { juce::FileOutputStream os(zipF); zb.writeToStream(os, nullptr); }
        rep.clear(); const int n = lib.importFile(zipF, rep);
        check(n == 1 && !root.getChildFile("evil.velvet").exists() && !root.getParentDirectory().getChildFile("evil.velvet").exists(), "zip bank imported, unsafe path refused");
        lib.rescan(); check(lib.find("Zip Tine", "Zip Cat") >= 0, "bank sound appears after rescan");
        int cnt = 0; auto ex = tmp.getChildFile("export.zip");
        const bool exOk = lib.exportBank(ex, "Test", cnt).wasOk();
        check(exOk && cnt >= 2 && juce::ZipFile(ex).getNumEntries() == cnt + 1, "EXPORT BANK writes a zip (" + juce::String(cnt) + " sounds)");
        PresetLibrary::userDir().getChildFile("Mine").getChildFile("Broken2.velvet").deleteFile();
    }

    if (argc > 2) { // check an external bank: import it, render every sound, require sound under 0 dBFS
        PresetLibrary lib; juce::StringArray rep; const int n = lib.importFile(juce::File(argv[2]), rep); lib.rescan();
        int bad = 0, count = 0;
        for (auto& e : lib.all()) if (e.bank == juce::File(argv[2]).getFileNameWithoutExtension()) {
            ++count; velvet::Synth sy; sy.params = e.params; sy.prepare(44100);
            for (int k = 0; k < 8; ++k) sy.noteOn(48 + k * 3, 1.f);
            float pk = 0; std::vector<float> L(256), R(256);
            for (int b = 0; b < 172; ++b) { std::fill(L.begin(), L.end(), 0.f); std::fill(R.begin(), R.end(), 0.f); sy.render(L.data(), R.data(), 256);
                for (int i = 0; i < 256; ++i) pk = std::max({pk, std::abs(L[i]), std::abs(R[i])}); }
            if (!(pk > 0.02f && pk <= 1.f)) { ++bad; std::printf("  bad: %s peak %.3f\n", e.name.toRawUTF8(), pk); }
        }
        check(n == 30 && count == 30 && bad == 0 && lib.problems().isEmpty(), "bank " + juce::String(argv[2]) + ": imported " + juce::String(n) + ", rendered " + juce::String(count) + ", bad " + juce::String(bad));
        std::printf(fails ? "FAILED\n" : "ALL PASSED\n"); return fails ? 1 : 0;
    }
    VelvetProcessor proc;
    proc.setPlayConfigDetails(0, 2, 48000, 512); proc.prepareToPlay(48000, 512);
    { // state save/restore keeps every parameter even if the preset file is gone
        proc.loadPreset(proc.library.find("My Bell", "Mine"));
        auto before = proc.readParams(); juce::MemoryBlock mb; proc.getStateInformation(mb);
        PresetLibrary::userDir().getChildFile("Mine").getChildFile("My Bell.velvet").moveFileTo(root.getChildFile("moved.velvet"));
        proc.library.rescan();
        proc.loadPreset(0); proc.setStateInformation(mb.getData(), (int) mb.getSize());
        check(sameParams(before, proc.readParams()) && proc.presetName() == "My Bell" && proc.currentPreset() == -1, "project reopens with all parameters when the preset file is missing");
        root.getChildFile("moved.velvet").moveFileTo(PresetLibrary::userDir().getChildFile("Mine").getChildFile("My Bell.velvet"));
        proc.library.rescan();
    }
    proc.loadPreset(proc.library.find("Midnight Glass", "Bell"));
    std::unique_ptr<juce::AudioProcessorEditor> base(proc.createEditor());
    auto* ed = static_cast<VelvetEditor*>(base.get());
    ed->setSize(920, 620);
    for (int n : {60, 64, 67}) proc.keyboardState.noteOn(1, n, 0.8f);
    juce::AudioBuffer<float> buf(2, 512); juce::MidiBuffer midi; float peak = 0;
    for (int i = 0; i < 40; ++i) { midi.clear(); proc.processBlock(buf, midi); peak = std::max(peak, buf.getMagnitude(0, 512)); }
    check(peak > 0.05f && peak <= 1.0f, "processor plays the on-screen keys (peak " + juce::String(peak, 3) + ")");
    const char* names[3] = {"Play", "Sounds", "Edit"};
    for (int p = 0; p < 3; ++p) {
        ed->showPage(p);
        for (int k = 0; k < 8; ++k) juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
        juce::PNGImageFormat png; juce::FileOutputStream os(out.getChildFile(juce::String(names[p]) + ".png"));
        os.setPosition(0); os.truncate(); png.writeImageToStream(img, os);
    }
    base.reset();
    root.deleteRecursively();
    std::printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails ? 1 : 0;
}
