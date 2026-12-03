#include "PresetLibrary.h"
#include "Engine/Preset.h"

using namespace juce;

namespace {
File& rootOverride() { static File f; return f; }

// v2 field table: one place lists every saved parameter
struct FField { const char* key; float velvet::Params::*m; };
struct BField { const char* key; bool velvet::Params::*m; };
const FField kFloats[] = {
    {"posA", &velvet::Params::posA}, {"posB", &velvet::Params::posB}, {"detuneA", &velvet::Params::detA}, {"detuneB", &velvet::Params::detB},
    {"levelA", &velvet::Params::levA}, {"levelB", &velvet::Params::levB}, {"semitonesB", &velvet::Params::semiB},
    {"sub", &velvet::Params::sub}, {"noise", &velvet::Params::noise}, {"glide", &velvet::Params::glide},
    {"cutoffHz", &velvet::Params::cutoff}, {"reso", &velvet::Params::reso}, {"drive", &velvet::Params::drive},
    {"attack", &velvet::Params::attack}, {"decay", &velvet::Params::decay}, {"sustain", &velvet::Params::sustain}, {"release", &velvet::Params::release},
    {"lfoDepth", &velvet::Params::lfoDepth}, {"lfoPhase", &velvet::Params::lfoPhase},
    {"tone", &velvet::Params::tone}, {"space", &velvet::Params::space}, {"movement", &velvet::Params::movement}, {"dirtMacro", &velvet::Params::dirtMacro},
};
const BField kBools[] = {{"chorus", &velvet::Params::chorus}, {"delay", &velvet::Params::delay}, {"reverb", &velvet::Params::reverb},
                         {"dirt", &velvet::Params::dirt}, {"lofi", &velvet::Params::lofi}};

String translateCharacter(const String& it) {
    for (int i = 0; i < velvet::kNumCharacterEN; ++i)
        if (it == velvet::kCharacterEN[i][0]) return velvet::kCharacterEN[i][1];
    return it;
}
int waveIndex(const var& v, int def) {
    const int w = velvet::waveFromName(v.toString().toRawUTF8());
    return w < 0 ? def : w;
}
}

File PresetLibrary::root() {
    if (rootOverride() != File()) return rootOverride();
    return File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("VELVET");
}
void PresetLibrary::setRootForTests(const File& f) { rootOverride() = f; }

PresetLibrary::PresetLibrary() { rescan(); }

String PresetLibrary::safeName(const String& s) {
    auto r = File::createLegalFileName(s.trim()).removeCharacters("/\\.");
    return r.isEmpty() ? String("Untitled") : r.substring(0, 60);
}

void PresetLibrary::addFactory() {
    for (int i = 0; i < velvet::kNumFactory; ++i) {
        const auto& r = velvet::kFactory[i];
        PresetEntry e; e.name = r.name; e.category = r.category; e.character = r.character; e.params = velvet::paramsFromRow(r);
        entries.push_back(std::move(e));
    }
}

void PresetLibrary::rescan() {
    entries.clear(); errors.clear();
    addFactory();
    if (userDir().isDirectory()) scanFolder(userDir(), "User");
    if (banksDir().isDirectory())
        for (auto& d : banksDir().findChildFiles(File::findDirectories, false))
            scanFolder(d.getChildFile("presets").isDirectory() ? d.getChildFile("presets") : d, d.getFileName());
}

void PresetLibrary::scanFolder(const File& dir, const String& bank) {
    auto files = dir.findChildFiles(File::findFiles, true, "*.velvet");
    files.sort();
    for (auto& f : files) {
        PresetEntry e; String err;
        if (f.getSize() > 256 * 1024) { errors.add(f.getFileName() + ": file too big"); continue; }
        if (!parse(f.loadFileAsString(), e, err)) { errors.add(f.getFileName() + ": " + err); continue; }
        if (e.name.isEmpty()) e.name = f.getFileNameWithoutExtension();
        if (e.category.isEmpty()) e.category = f.getParentDirectory() == dir ? String("User") : f.getParentDirectory().getFileName();
        e.bank = bank; e.file = f;
        entries.push_back(std::move(e));
    }
}

int PresetLibrary::find(const String& name, const String& category) const {
    for (int i = (int) entries.size() - 1; i >= 0; --i)        // user and bank sounds win over factory ones
        if (entries[(size_t) i].name == name && (category.isEmpty() || entries[(size_t) i].category == category)) return i;
    return -1;
}

StringArray PresetLibrary::categories() const {
    StringArray c; for (auto& e : entries) c.addIfNotAlreadyThere(e.category); return c;
}

String PresetLibrary::toJson(const PresetEntry& e) {
    auto* o = new DynamicObject();
    o->setProperty("formatVersion", 2);
    o->setProperty("name", e.name); o->setProperty("category", e.category); o->setProperty("character", e.character);
    o->setProperty("oscA", velvet::waveNames()[e.params.waveA]); o->setProperty("oscB", velvet::waveNames()[e.params.waveB]);
    o->setProperty("lfoRate", velvet::divNames()[jlimit(0, velvet::kNumDivs - 1, e.params.lfoRate)]);
    for (auto& f : kFloats) o->setProperty(f.key, (double) (e.params.*(f.m)));
    for (auto& b : kBools) o->setProperty(b.key, e.params.*(b.m));
    return JSON::toString(var(o), false);
}

bool PresetLibrary::parse(const String& json, PresetEntry& out, String& err) {
    var v;
    const auto r = JSON::parse(json, v);
    if (r.failed() || !v.isObject()) { err = "not a valid preset file"; return false; }
    auto* o = v.getDynamicObject();
    const int fmt = (int) o->getProperty("formatVersion");
    out.name = o->getProperty("name").toString();
    out.category = o->getProperty("category").toString();
    if (fmt <= 1) {
        // v1 (Python generator): rebuild with the factory rules
        const std::string n = out.name.toStdString(), c = out.category.toStdString(), a = o->getProperty("oscA").toString().toStdString(),
                          b = o->getProperty("oscB").toString().toStdString(), fx = o->getProperty("effects").toString().toStdString();
        const String chIt = o->getProperty("character").toString();
        if (a.empty()) { err = "missing oscA"; return false; }
        velvet::PresetRow row{n.c_str(), c.c_str(), a.c_str(), b.empty() ? "-" : b.c_str(), (int) o->getProperty("semitonesB"),
                              o->hasProperty("cutoffHz") ? (float) (double) o->getProperty("cutoffHz") : 3000.f,
                              o->hasProperty("attack") ? (float) (double) o->getProperty("attack") : .005f,
                              o->hasProperty("release") ? (float) (double) o->getProperty("release") : .5f, fx.c_str(), ""};
        out.params = velvet::paramsFromRow(row);
        out.character = translateCharacter(chIt);
    } else {
        velvet::Params p;                                 // missing fields keep defaults, unknown fields ignored
        p.waveA = waveIndex(o->getProperty("oscA"), p.waveA); p.waveB = waveIndex(o->getProperty("oscB"), p.waveB);
        for (int i = 0; i < velvet::kNumDivs; ++i) if (o->getProperty("lfoRate").toString() == velvet::divNames()[i]) p.lfoRate = i;
        for (auto& f : kFloats) if (o->hasProperty(f.key)) {
            const double x = o->getProperty(f.key);
            if (std::isfinite(x)) p.*(f.m) = (float) x;
        }
        for (auto& b : kBools) if (o->hasProperty(b.key)) p.*(b.m) = (bool) o->getProperty(b.key);
        // keep values inside the parameter ranges
        p.cutoff = jlimit(20.f, 20000.f, p.cutoff); p.reso = jlimit(0.f, 1.f, p.reso); p.drive = jlimit(0.f, 1.f, p.drive);
        p.attack = jlimit(.001f, 4.f, p.attack); p.decay = jlimit(.01f, 4.f, p.decay); p.sustain = jlimit(0.f, 1.f, p.sustain);
        p.release = jlimit(.01f, 6.f, p.release); p.levA = jlimit(-60.f, 0.f, p.levA); p.levB = jlimit(-60.f, 0.f, p.levB);
        p.sub = jlimit(-60.f, 0.f, p.sub); p.noise = jlimit(-60.f, 0.f, p.noise); p.semiB = jlimit(-24.f, 24.f, p.semiB);
        out.params = p;
        out.character = o->getProperty("character").toString();
    }
    return true;
}

int PresetLibrary::importFile(const File& f, StringArray& report) {
    int added = 0;
    if (f.hasFileExtension("velvet")) {
        PresetEntry e; String err;
        if (!parse(f.loadFileAsString(), e, err)) { report.add(f.getFileName() + ": " + err); return 0; }
        if (e.name.isEmpty()) e.name = f.getFileNameWithoutExtension();
        if (e.category.isEmpty()) e.category = "User";
        auto dest = userDir().getChildFile(safeName(e.category)).getChildFile(safeName(e.name) + ".velvet");
        dest.getParentDirectory().createDirectory();
        if (f != dest && !f.copyFileTo(dest)) { report.add(f.getFileName() + ": could not copy"); return 0; }
        report.add(e.name + " (" + e.category + ")");
        return 1;
    }
    if (f.hasFileExtension("zip")) {
        ZipFile zip(f);
        const auto bankDir = banksDir().getChildFile(safeName(f.getFileNameWithoutExtension()));
        bankDir.createDirectory();
        for (int i = 0; i < zip.getNumEntries(); ++i) {
            const auto* z = zip.getEntry(i);
            const String path = z->filename.replaceCharacter('\\', '/');
            const auto target = bankDir.getChildFile(path);
            // refuse anything that would land outside the bank folder
            if (path.startsWith("/") || path.contains("..") || path.containsChar(':') || !target.isAChildOf(bankDir)) {
                report.add("skipped unsafe path: " + path); continue;
            }
            if (path.endsWith("/")) continue;
            const String ext = target.getFileExtension().toLowerCase();
            if (ext != ".velvet" && ext != ".json" && ext != ".wav" && ext != ".txt" && ext != ".md") { report.add("skipped: " + path); continue; }
            if (z->uncompressedSize > 64 * 1024 * 1024) { report.add("skipped (too big): " + path); continue; }
            if (zip.uncompressEntry(i, bankDir, true).failed()) { report.add("could not extract: " + path); continue; }
            if (ext == ".velvet") ++added;
        }
        report.add(String(added) + " sounds from bank " + bankDir.getFileName());
        return added;
    }
    report.add(f.getFileName() + ": use .velvet or .zip");
    return 0;
}

Result PresetLibrary::saveUser(const String& name, const String& category, const String& character, const velvet::Params& p, File& written) {
    PresetEntry e; e.name = name.trim(); e.category = category.trim().isEmpty() ? String("User") : category.trim(); e.character = character.trim(); e.params = p;
    if (e.name.isEmpty()) return Result::fail("Name is empty");
    written = userDir().getChildFile(safeName(e.category)).getChildFile(safeName(e.name) + ".velvet");
    written.getParentDirectory().createDirectory();
    return written.replaceWithText(toJson(e)) ? Result::ok() : Result::fail("Could not write " + written.getFullPathName());
}

Result PresetLibrary::exportBank(const File& zipOut, const String& bankName, int& count) {
    count = 0;
    ZipFile::Builder b;
    for (auto& f : userDir().findChildFiles(File::findFiles, true, "*.velvet")) {
        b.addFile(f, 6, "presets/" + f.getParentDirectory().getFileName() + "/" + f.getFileName()); ++count;
    }
    if (count == 0) return Result::fail("No saved sounds to export yet. Use SAVE first.");
    auto* o = new DynamicObject(); o->setProperty("name", bankName); o->setProperty("formatVersion", 2); o->setProperty("sounds", count);
    o->setProperty("license", "Write here who made these sounds and how they may be shared.");
    const auto tmp = File::createTempFile(".json"); tmp.replaceWithText(JSON::toString(var(o)));
    b.addFile(tmp, 6, "bank.json");
    zipOut.deleteFile();
    FileOutputStream os(zipOut);
    if (!os.openedOk()) { tmp.deleteFile(); return Result::fail("Could not write " + zipOut.getFullPathName()); }
    const bool ok = b.writeToStream(os, nullptr);
    os.flush(); tmp.deleteFile();
    return ok ? Result::ok() : Result::fail("Zip failed");
}
