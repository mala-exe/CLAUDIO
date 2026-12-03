// Renders the three pages to PNG (scale 2) and checks the processor makes sound. Linux/CI only.
#include <juce_gui_basics/juce_gui_basics.h>
#include "Plugin/PluginProcessor.h"
#include "Plugin/PluginEditor.h"

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out(argc > 1 ? argv[1] : "snap");
    out.createDirectory();
    VelvetProcessor proc;
    proc.setPlayConfigDetails(0, 2, 48000, 512); proc.prepareToPlay(48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base(proc.createEditor());
    auto* ed = static_cast<VelvetEditor*>(base.get());
    ed->setSize(920, 620);
    // hold C-major triad
    for (int n : {60, 64, 67}) proc.keyboardState.noteOn(1, n, 0.8f);
    juce::AudioBuffer<float> buf(2, 512); juce::MidiBuffer midi; float peak = 0;
    for (int i = 0; i < 40; ++i) { midi.clear(); proc.processBlock(buf, midi); peak = std::max(peak, buf.getMagnitude(0, 512)); }
    std::printf("peak after triad: %.3f\n", peak);
    const char* names[3] = {"Play", "Sounds", "Edit"};
    for (int p = 0; p < 3; ++p) {
        ed->showPage(p);
        for (int k = 0; k < 8; ++k) juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
        juce::PNGImageFormat png; juce::FileOutputStream os(out.getChildFile(juce::String(names[p]) + ".png"));
        os.setPosition(0); os.truncate(); png.writeImageToStream(img, os);
    }
    base.reset();
    return 0;
}
