// Sound library: factory sounds (built in) + user presets + banks read from Documents/VELVET.
// Message thread only.
#pragma once
#include <juce_core/juce_core.h>
#include "Engine/Synth.h"

struct PresetEntry {
    juce::String name, category, character, bank;   // bank: "" = factory, "User" = saved by you, else bank name
    velvet::Params params;
    juce::File file;                                  // empty for factory sounds
    bool isFactory() const { return bank.isEmpty(); }
};

class PresetLibrary {
public:
    PresetLibrary();
    static juce::File root();                                  // Documents/VELVET (overridable for tests)
    static void setRootForTests(const juce::File& f);
    static juce::File userDir() { return root().getChildFile("Presets"); }
    static juce::File banksDir() { return root().getChildFile("Banks"); }

    void rescan();
    const std::vector<PresetEntry>& all() const { return entries; }
    int size() const { return (int) entries.size(); }
    int find(const juce::String& name, const juce::String& category) const;
    const juce::StringArray& problems() const { return errors; }  // files that could not be read
    juce::StringArray categories() const;                         // in order of first appearance

    // Import a .velvet file or a .zip bank. Adds a line per result to report.
    int importFile(const juce::File& f, juce::StringArray& report);
    juce::Result saveUser(const juce::String& name, const juce::String& category, const juce::String& character,
                          const velvet::Params& p, juce::File& written);
    juce::Result exportBank(const juce::File& zipOut, const juce::String& bankName, int& count);

    static juce::String toJson(const PresetEntry& e);
    static bool parse(const juce::String& json, PresetEntry& out, juce::String& err);
    static juce::String safeName(const juce::String& s);

private:
    void addFactory();
    void scanFolder(const juce::File& dir, const juce::String& bank);
    std::vector<PresetEntry> entries;
    juce::StringArray errors;
};
