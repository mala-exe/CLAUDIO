#include "PluginEditor.h"
#include "BinaryData.h"
#include <set>
#include "PresetLibrary.h"

using namespace juce;

namespace ui {
const Colour BG(0xff121212), SF(0xff1c1c1e), BD(0xff27272a), B2(0xff52525b), TX(0xffededed), MU(0xffa1a1aa), AC(0xff6d4ab8);
constexpr int W = 920, H = 620;

struct Fonts {
    Typeface::Ptr bitter, dmMed, dmSemi;
    Fonts() {
        bitter = Typeface::createSystemTypefaceFor(BinaryData::BitterSemiBold_ttf, BinaryData::BitterSemiBold_ttfSize);
        dmMed = Typeface::createSystemTypefaceFor(BinaryData::DMSansMedium_ttf, BinaryData::DMSansMedium_ttfSize);
        dmSemi = Typeface::createSystemTypefaceFor(BinaryData::DMSansSemiBold_ttf, BinaryData::DMSansSemiBold_ttfSize);
    }
};
Fonts& fonts() { static Fonts f; return f; }
Font bitter(float px, float ls = -0.02f) { return Font(FontOptions(fonts().bitter)).withPointHeight(px).withExtraKerningFactor(ls); }
Font dm(float px, bool semi = false) { return Font(FontOptions(semi ? fonts().dmSemi : fonts().dmMed)).withPointHeight(px); }

void text(Graphics& g, const String& s, float x, float y, const Font& f, Colour c, Justification j = Justification::left) {
    g.setFont(f); g.setColour(c); g.drawSingleLineText(s, roundToInt(x), roundToInt(y), j);
}
void line(Graphics& g, float x0, float y0, float x1, float y1, Colour c = BD, float w = 1.f) { g.setColour(c); g.drawLine(x0, y0, x1, y1, w); }
Path polyline(const std::vector<Point<float>>& p) { Path path; for (size_t i = 0; i < p.size(); ++i) i ? path.lineTo(p[i]) : path.startNewSubPath(p[i]); return path; }
void stroke(Graphics& g, const std::vector<Point<float>>& p, Colour c = TX, float w = 1.5f) {
    g.setColour(c); g.strokePath(polyline(p), PathStrokeType(w, PathStrokeType::curved, PathStrokeType::rounded));
}
void heart(Graphics& g, float x, float y, float s, bool filled, Colour c) {
    const float h[9][2] = {{0, 8}, {-9, 0}, {-9, -5}, {-5, -8}, {0, -4}, {5, -8}, {9, -5}, {9, 0}, {0, 8}};
    Path p; for (int i = 0; i < 9; ++i) { Point<float> q(x + h[i][0] * s, y + h[i][1] * s); i ? p.lineTo(q) : p.startNewSubPath(q); }
    p.closeSubPath(); g.setColour(c);
    if (filled) g.fillPath(p); else g.strokePath(p, PathStrokeType(1.5f, PathStrokeType::curved, PathStrokeType::rounded));
}

// ---- category icons, 1.5 px line, drawn around (x,y)
void icon(Graphics& g, const String& k, float x, float y, Colour c = TX) {
    auto P = [&](std::initializer_list<std::pair<float, float>> pts) {
        std::vector<Point<float>> v; for (auto& q : pts) v.push_back({x + q.first, y + q.second}); stroke(g, v, c, 1.5f);
    };
    auto circ = [&](float a, float b, float r) { g.setColour(c); g.drawEllipse(x + a - r, y + b - r, 2 * r, 2 * r, 1.5f); };
    g.setColour(c);
    if (k == "All") { for (float a : {-8.f, 2.f}) for (float b : {-8.f, 2.f}) g.drawRect(x + a, y + b, 6.f, 6.f, 1.f); }
    else if (k == "Saved") heart(g, x, y, 1.f, false, c);
    else if (k == "Keys") {
        g.drawRect(x - 11, y - 9, 22.f, 18.f, 2.f);
        for (float a : {-4.f, 4.f}) { P({{a, -9}, {a, 9}}); g.fillRect(x + a - 2, y - 9, 4.f, 9.f); }
    }
    else if (k == "Pad") { for (float b : {-6.f, 0.f, 6.f}) { std::vector<Point<float>> v; for (int i = -11; i <= 11; ++i) v.push_back({x + i, y + b + 3 * std::sin(i / 3.5f)}); stroke(g, v, c); } }
    else if (k == "Bell") { P({{-10, 6}, {-7, 2}, {-7, -3}, {-4, -8}, {0, -9}, {4, -8}, {7, -3}, {7, 2}, {10, 6}, {-10, 6}}); P({{-3, 10}, {3, 10}}); }
    else if (k == "Pluck") P({{0, 11}, {-6, 3}, {-10, -4}, {-8, -8}, {0, -10}, {8, -8}, {10, -4}, {6, 3}, {0, 11}});
    else if (k == "Lead") P({{-11, 4}, {-5, -8}, {-5, 8}, {3, -8}, {3, 8}, {11, -4}});
    else if (k == "808") { circ(0, 0, 11); circ(0, 0, 4); }
    else if (k == "Strings") { Path p; p.startNewSubPath(x - 11, y + 6); p.quadraticTo(x, y - 14, x + 11, y + 6); g.strokePath(p, PathStrokeType(1.5f)); P({{-11, 6}, {11, 6}}); }
    else if (k == "Choir") {
        for (float a : {-8.f, 0.f, 8.f}) {
            const float dy = a == 0 ? -2.f : 0.f; circ(a, -5 + dy, 3);
            Path p; p.startNewSubPath(x + a - 4.5f, y + 8); p.quadraticTo(x + a, y + 0 + dy, x + a + 4.5f, y + 8); g.strokePath(p, PathStrokeType(1.5f));
        }
    }
    else if (k == "Flute") { g.drawRoundedRectangle(x - 11, y - 3.5f, 22.f, 7.f, 3.f, 1.5f); for (float a : {-4.f, 1.f, 6.f}) g.fillEllipse(x + a - 1, y - 1, 2.f, 2.f); }
    else if (k == "FX") { P({{0, -10}, {0, 10}}); P({{-10, 0}, {10, 0}}); P({{-5.5f, -5.5f}, {5.5f, 5.5f}}); P({{-5.5f, 5.5f}, {5.5f, -5.5f}}); }
    else { circ(0, 0, 9); P({{-4, 0}, {4, 0}}); P({{0, -4}, {0, 4}}); }   // user-made category
}

// ---- persistent favourites (Documents/VELVET/favorites.txt)
struct Favourites {
    std::set<String> names;
    File file() const { return File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("VELVET").getChildFile("favorites.txt"); }
    Favourites() { StringArray l; l.addLines(file().loadFileAsString()); for (auto& s : l) if (s.isNotEmpty()) names.insert(s.trim()); }
    bool has(const String& n) const { return names.count(n) > 0; }
    void toggle(const String& n) {
        if (!names.erase(n)) names.insert(n);
        StringArray l; for (auto& s : names) l.add(s);
        file().getParentDirectory().createDirectory(); file().replaceWithText(l.joinIntoString("\n"));
    }
};
Favourites& favs() { static Favourites f; return f; }

constexpr int kNumCats = 12;
const char* const kCats[kNumCats] = {"All", "Saved", "Keys", "Pad", "Bell", "Pluck", "Lead", "808", "Strings", "Choir", "Flute", "FX"};
} // namespace ui

using namespace ui;

//==============================================================================
class VButton : public Component {
public:
    VButton(const String& t) : label(t) { setMouseClickGrabsKeyboardFocus(false); setWantsKeyboardFocus(true); setMouseCursor(MouseCursor::PointingHandCursor); }
    String label; bool on = false, enabledLook = true; std::function<void()> onClick;
    void setOn(bool b) { if (on != b) { on = b; repaint(); } }
    void paint(Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(.5f);
        g.setColour(on ? AC : SF); g.fillRoundedRectangle(r, 4.f);
        Colour st = on ? AC : (hover && enabledLook ? B2 : BD);
        if (hasKeyboardFocus(false)) st = TX;
        g.setColour(st); g.drawRoundedRectangle(r, 4.f, 1.f);
        text(g, label, getWidth() / 2.f, getHeight() / 2.f + 4.f, dm(12, true), enabledLook ? TX : MU, Justification::centred);
        if (down && enabledLook) { g.setColour(Colours::white.withAlpha(.06f)); g.fillRoundedRectangle(r, 4.f); }
    }
    void mouseEnter(const MouseEvent&) override { hover = true; repaint(); }
    void mouseExit(const MouseEvent&) override { hover = false; repaint(); }
    void mouseDown(const MouseEvent&) override { down = true; repaint(); }
    void mouseUp(const MouseEvent& e) override { down = false; repaint(); if (enabledLook && contains(e.getPosition().toFloat()) && onClick) onClick(); }
    bool keyPressed(const KeyPress& k) override { if (k == KeyPress::returnKey && hasKeyboardFocus(false) && onClick) { onClick(); return true; } return false; }
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
private:
    bool hover = false, down = false;
};

class ParamToggle : public VButton {
public:
    ParamToggle(AudioProcessorValueTreeState& s, const String& id, const String& t)
        : VButton(t), param(*s.getParameter(id)), att(param, [this](float v) { setOn(v > .5f); }) {
        att.sendInitialUpdate();
        onClick = [this] { att.setValueAsCompleteGesture(param.getValue() > .5f ? 0.f : 1.f); };
    }
private:
    RangedAudioParameter& param; ParameterAttachment att;
};

class HitArea : public Component {
public:
    std::function<void()> onClick;
    HitArea() { setMouseCursor(MouseCursor::PointingHandCursor); setMouseClickGrabsKeyboardFocus(false); }
    void mouseUp(const MouseEvent& e) override { if (contains(e.getPosition().toFloat()) && onClick) onClick(); }
};

class Knob : public Component {
public:
    Knob(AudioProcessorValueTreeState& s, const String& id, const String& lab, std::function<String(float)> f = nullptr)
        : param(*s.getParameter(id)), label(lab), fmt(std::move(f)),
          att(param, [this](float v) { norm = param.convertTo0to1(v); repaint(); if (onChange) onChange(); }) {
        att.sendInitialUpdate(); setMouseCursor(MouseCursor::UpDownResizeCursor); setMouseClickGrabsKeyboardFocus(false);
    }
    std::function<void()> onChange;
    void centreAt(float cx, float cy) { setBounds(roundToInt(cx - 45), roundToInt(cy - 30), 90, fmt ? 100 : 80); cx_ = 45; cy_ = 30; }
    float real() const { return param.convertFrom0to1(norm); }
    void paint(Graphics& g) override {
        const float r = 22.f, cx = cx_, cy = cy_;
        const float a0 = -135.f * MathConstants<float>::pi / 180.f, span = 270.f * MathConstants<float>::pi / 180.f;
        Path track, val;
        track.addCentredArc(cx, cy, r, r, 0, a0, a0 + span, true);
        g.setColour(B2); g.strokePath(track, PathStrokeType(2.f));
        if (norm > 0.001f) { val.addCentredArc(cx, cy, r, r, 0, a0, a0 + span * norm, true); g.setColour(TX); g.strokePath(val, PathStrokeType(2.f)); }
        g.setColour(SF); g.fillEllipse(cx - (r - 6), cy - (r - 6), 2 * (r - 6), 2 * (r - 6));
        g.setColour(BD); g.drawEllipse(cx - (r - 6), cy - (r - 6), 2 * (r - 6), 2 * (r - 6), 1.f);
        const float a = a0 + span * norm;
        Line<float> p(cx + 3 * std::sin(a), cy - 3 * std::cos(a), cx + (r - 7) * std::sin(a), cy - (r - 7) * std::cos(a));
        g.setColour(TX); g.drawLine(p, 2.f);
        text(g, label, cx, cy + r + 15, dm(11, true), TX, Justification::centred);
        if (fmt) text(g, fmt(real()), cx, cy + r + 30, dm(11), MU, Justification::centred);
    }
    void mouseDown(const MouseEvent& e) override { att.beginGesture(); startNorm = param.getValue(); startY = e.position.y; }
    void mouseDrag(const MouseEvent& e) override {
        const bool fine = e.mods.isCtrlDown() || e.mods.isShiftDown() || e.mods.isCommandDown();
        const float n = jlimit(0.f, 1.f, startNorm + (startY - e.position.y) / (fine ? 1000.f : 200.f));
        att.setValueAsPartOfGesture(param.convertFrom0to1(n));
    }
    void mouseUp(const MouseEvent&) override { att.endGesture(); }
    void mouseDoubleClick(const MouseEvent&) override { att.setValueAsCompleteGesture(param.convertFrom0to1(param.getDefaultValue())); }
    void mouseWheelMove(const MouseEvent& e, const MouseWheelDetails& w) override {
        att.setValueAsCompleteGesture(param.convertFrom0to1(jlimit(0.f, 1.f, param.getValue() + w.deltaY * (e.mods.isShiftDown() ? .02f : .1f))));
    }
private:
    RangedAudioParameter& param; String label; std::function<String(float)> fmt; ParameterAttachment att;
    float norm = 0, startNorm = 0, startY = 0, cx_ = 45, cy_ = 30;
};

// value formatters
static String fDb(float v) { return v <= -59.f ? String("Off") : String(roundToInt(v)) + " dB"; }
static String fCt(float v) { return String(roundToInt(v)) + " ct"; }
static String fPct(float v) { return String(roundToInt(v * 100)) + "%"; }
static String fNum(float v) { return String(roundToInt(v)); }
static String fHz(float v) { return v >= 1000.f ? String(v / 1000.f, 1) + " kHz" : String(roundToInt(v)) + " Hz"; }
static String fTime(float s) { return s < 1.f ? String(roundToInt(s * 1000)) + " ms" : String(s, 1) + " s"; }
static String fGlide(float v) { return v < 1.f ? String("Off") : String(roundToInt(v)) + " ms"; }
static String fDiv(float v) { return velvet::divNames()[jlimit(0, velvet::kNumDivs - 1, roundToInt(v))]; }

//==============================================================================
class Keyboard : public Component {
public:
    static constexpr int kWhite = 35, kBase = 36;
    explicit Keyboard(MidiKeyboardState& s) : state(s) { setMouseClickGrabsKeyboardFocus(false); }
    uint64_t mask() const { uint64_t m = 0; for (int i = 0; i < 64; ++i) if (state.isNoteOnForChannels(0xffff, kBase + i)) m |= (1ull << i); return m; }
    void refresh() { auto m = mask(); if (m != lastMask) { lastMask = m; repaint(); } }
    void paint(Graphics& g) override {
        line(g, 0, .5f, (float) W, .5f);
        const float w = (float) W / kWhite;
        for (int i = 0; i < kWhite; ++i) {
            g.setColour(isDown(whiteNote(i)) ? AC : TX); g.fillRect(i * w + .5f, 1.f, w - 1.f, 83.f);
        }
        for (int i = 0; i < kWhite - 1; ++i) if (hasBlack(i)) {
            auto r = blackRect(i); const bool d = isDown(whiteNote(i) + 1);
            g.setColour(d ? AC : BG); g.fillRect(r); g.setColour(d ? AC : BD); g.drawRect(r, 1.f);
        }
    }
    void mouseDown(const MouseEvent& e) override { press(e.position); }
    void mouseDrag(const MouseEvent& e) override { press(e.position); }
    void mouseUp(const MouseEvent&) override { release(); }
private:
    static int whiteNote(int i) { static const int o[7] = {0, 2, 4, 5, 7, 9, 11}; return kBase + (i / 7) * 12 + o[i % 7]; }
    static bool hasBlack(int i) { const int m = i % 7; return m == 0 || m == 1 || m == 3 || m == 4 || m == 5; }
    Rectangle<float> blackRect(int i) const { const float w = (float) W / kWhite; return {(i + 1) * w - w * .3f, 1.f, w * .6f, 50.f}; }
    bool isDown(int note) const { return state.isNoteOnForChannels(0xffff, note); }
    int noteAt(Point<float> p) const {
        const float w = (float) W / kWhite;
        for (int i = 0; i < kWhite - 1; ++i) if (hasBlack(i) && blackRect(i).contains(p)) return whiteNote(i) + 1;
        const int i = jlimit(0, kWhite - 1, (int) (p.x / w)); return whiteNote(i);
    }
    void press(Point<float> p) {
        const int n = noteAt(p);
        if (n != current) { release(); current = n; state.noteOn(1, n, 0.8f); }
    }
    void release() { if (current >= 0) { state.noteOff(1, current, 0.f); current = -1; } }
    MidiKeyboardState& state; int current = -1; uint64_t lastMask = ~0ull;
};

//==============================================================================
class SphereView : public Component {
public:
    SphereView() { setInterceptsMouseClicks(false, false); }
    void update(float level, float dt) {
        const bool active = level > 0.003f;
        lvl += (jmin(1.f, level * 2.5f) - lvl) * 0.25f;
        if (active || lvl > 0.003f) { time += dt; rot += dt * 0.5f * jmin(1.f, lvl * 4.f); repaint(); wasActive = true; }
        else if (wasActive) { wasActive = false; lvl = 0; repaint(); }
    }
    void paint(Graphics& g) override {
        const float R = 120.f, cx = 460.f, cy = 248.f - getY(), tilt = .38f;
        auto sph = [&](float lat, float lon, float& z) {
            const float amp = .045f + .05f * lvl;
            const float d = 1.f + amp * std::sin(lat * 7.f + time * 2.f) * std::sin((lon + rot) * 3.f + time);
            float x = R * d * std::cos(lat) * std::sin(lon + rot), y = R * d * std::sin(lat), zz = R * d * std::cos(lat) * std::cos(lon + rot);
            const float y2 = y * std::cos(tilt) - zz * std::sin(tilt); z = y * std::sin(tilt) + zz * std::cos(tilt);
            return Point<float>(cx + x, cy + y2);
        };
        Path front, back;
        auto split = [&](const std::vector<std::pair<Point<float>, float>>& p) {
            for (size_t i = 0; i + 1 < p.size(); ++i) {
                Path& t = (p[i].second + p[i + 1].second > 0) ? front : back;
                t.startNewSubPath(p[i].first); t.lineTo(p[i + 1].first);
            }
        };
        const float pi = MathConstants<float>::pi;
        for (int k = 1; k < 16; ++k) {
            std::vector<std::pair<Point<float>, float>> v;
            for (int j = 0; j <= 90; ++j) { float z; auto q = sph(-pi / 2 + pi * k / 16, j / 90.f * 2 * pi, z); v.push_back({q, z}); }
            split(v);
        }
        for (int k = 0; k < 12; ++k) {
            std::vector<std::pair<Point<float>, float>> v;
            for (int j = 0; j <= 60; ++j) { float z; auto q = sph(-pi / 2 + pi * j / 60.f, k / 12.f * 2 * pi, z); v.push_back({q, z}); }
            split(v);
        }
        g.setColour(TX.withAlpha(.12f)); g.strokePath(back, PathStrokeType(.9f));
        g.setColour(TX.withAlpha(.6f)); g.strokePath(front, PathStrokeType(.9f));
        g.setColour(B2);
        for (int i = 0; i < 96; ++i) {
            const float a = i / 96.f * 2 * pi, A = R + 18.f;
            const float wob = std::abs(std::sin(i * .23f + time * 2.f * lvl * 4.f) * std::cos(i * .09f));
            const float l = 3.f + (16.f + 22.f * lvl) * wob;
            g.drawLine(cx + A * std::cos(a), cy + A * std::sin(a), cx + (A + l) * std::cos(a), cy + (A + l) * std::sin(a), 1.5f);
        }
    }
private:
    float lvl = 0, time = 0, rot = 0; bool wasActive = true;
};

//==============================================================================
struct VelvetEditor::Impl {
    VelvetProcessor& proc;
    VelvetEditor& ed;

    String descFor() const {
        String c = proc.presetCharacter(); if (c.isNotEmpty()) c = c.substring(0, 1).toUpperCase() + c.substring(1) + ".";
        return proc.presetCategory() + ". " + c;
    }
    const PresetEntry& entry(int i) const { return proc.library.all()[(size_t) i]; }

    //---------------- header
    struct Header : Component {
        VelvetEditor::Impl& im; VButton save{"SAVE"}, play{"PLAY"}, sounds{"SOUNDS"}, edit{"EDIT"}; HitArea prev, next;
        explicit Header(VelvetEditor::Impl& i) : im(i) {
            for (auto* b : {&save, &play, &sounds, &edit}) addAndMakeVisible(*b);
            addAndMakeVisible(prev); addAndMakeVisible(next);
            save.setBounds(532, 10, 64, 44); play.setBounds(664, 10, 64, 44); sounds.setBounds(732, 10, 92, 44); edit.setBounds(828, 10, 68, 44);
            prev.setBounds(161, 11, 43, 42); next.setBounds(476, 11, 43, 42);
            play.onClick = [this] { im.ed.showPage(0); }; sounds.onClick = [this] { im.ed.showPage(1); }; edit.onClick = [this] { im.ed.showPage(2); };
            prev.onClick = [this] { im.step(-1); }; next.onClick = [this] { im.step(1); };
            save.onClick = [this] { im.saveDialog(); };
        }
        void paint(Graphics& g) override {
            text(g, "Velvet", 24, 40, bitter(24, -0.03f), TX);
            auto box = Rectangle<float>(160.5f, 10.5f, 359.f, 43.f);
            g.setColour(SF); g.fillRoundedRectangle(box, 4.f); g.setColour(BD); g.drawRoundedRectangle(box, 4.f, 1.f);
            line(g, 204, 11, 204, 53); line(g, 476, 11, 476, 53);
            auto chev = [&](float x, float y, float d) { stroke(g, {{x + 3 * d, y - 6}, {x - 3 * d, y}, {x + 3 * d, y + 6}}); };
            chev(182, 32, 1); chev(498, 32, -1);
            String cat = im.proc.presetCategory(); if (GlyphArrangement::getStringWidth(dm(12), cat) > 52) cat = cat.substring(0, 6) + "..";
            text(g, cat, 220, 37, dm(12), MU);
            String nm = im.proc.presetName();
            while (nm.length() > 4 && GlyphArrangement::getStringWidth(bitter(16), nm) > 200) nm = nm.dropLastCharacters(3) + "..";
            text(g, nm, 354, 38, bitter(16), TX, Justification::centred);
            line(g, 0, 64.5f, (float) W, 64.5f);
        }
    } header{*this};

    //---------------- PLAY
    struct PlayPage : Component {
        VelvetEditor::Impl& im; SphereView sphere; OwnedArray<Knob> knobs;
        explicit PlayPage(VelvetEditor::Impl& i) : im(i) {
            sphere.setBounds(0, 65, W, 360); addAndMakeVisible(sphere);   // sphere draws in page coordinates
            const char* ids[] = {"tone", "space", "movement", "dirtMacro"}; const char* lab[] = {"TONE", "SPACE", "MOVEMENT", "DIRT"};
            for (int k = 0; k < 4; ++k) { auto* kn = knobs.add(new Knob(im.proc.apvts, ids[k], lab[k])); addAndMakeVisible(kn); kn->centreAt(220.f + k * 128, 474); }
            auto* v = knobs.add(new Knob(im.proc.apvts, "volume", "VOLUME")); addAndMakeVisible(v); v->centreAt(792, 474);
        }
        void paint(Graphics& g) override {
            text(g, im.descFor(), 460, 432, dm(13), MU, Justification::centred);
            line(g, 710.5f, 454, 710.5f, 514);
        }
    } play{*this};

    //---------------- SOUNDS
    struct Row : Component {
        VelvetEditor::Impl& im; int idx;
        Row(VelvetEditor::Impl& i, int n) : im(i), idx(n) { setMouseCursor(MouseCursor::PointingHandCursor); setMouseClickGrabsKeyboardFocus(false); }
        void paint(Graphics& g) override {
            const auto& r = im.entry(idx); const bool sel = idx == im.proc.currentPreset();
            if (sel) { g.setColour(AC); g.fillRoundedRectangle(0, 4, 416, 52, 4.f); } else line(g, 0, 59.5f, 416, 59.5f);
            String nm = r.name; while (nm.length() > 4 && GlyphArrangement::getStringWidth(bitter(16), nm) > 240) nm = nm.dropLastCharacters(3) + "..";
            text(g, nm, 16, 36, bitter(16), TX);
            String ch = r.isFactory() ? r.character : (r.character.isNotEmpty() ? r.character + ", " : String()) + r.bank.toLowerCase();
            text(g, ch, 360, 35, dm(12), sel ? TX : MU, Justification::right);
            const bool f = favs().has(r.name);
            heart(g, 388, 30, .8f, f, (f || sel) ? TX : MU);
        }
        void mouseUp(const MouseEvent& e) override {
            if (e.position.x > 368) { favs().toggle(im.entry(idx).name); im.sounds.rebuild(); }
            else { im.proc.loadPreset(idx); im.presetChanged(); }
        }
    };
    struct ListContent : Component { OwnedArray<Row> rows; };
    struct CatButton : Component {
        VelvetEditor::Impl& im; String c;
        CatButton(VelvetEditor::Impl& i, const String& n) : im(i), c(n) { setMouseCursor(MouseCursor::PointingHandCursor); setMouseClickGrabsKeyboardFocus(false); }
        void paint(Graphics& g) override {
            const bool on = im.sounds.cat == c; const float cx = getWidth() / 2.f;
            g.setColour(on ? AC : SF); g.fillEllipse(cx - 28, 3, 56, 56); g.setColour(on ? AC : BD); g.drawEllipse(cx - 28, 3, 56, 56, 1.f);
            icon(g, c, cx, 31);
            String lab = c; while (lab.length() > 3 && GlyphArrangement::getStringWidth(dm(13), lab) > 70) lab = lab.dropLastCharacters(3) + "..";
            text(g, lab, cx, 54 + 17, dm(13, on), TX, Justification::centred);
            text(g, String(im.countFor(c)), cx, 54 + 34, dm(11), MU, Justification::centred);
        }
        void mouseUp(const MouseEvent&) override { im.sounds.cat = c; im.sounds.rebuild(); }
    };
    struct SoundsPage : Component, TextEditor::Listener {
        VelvetEditor::Impl& im; String cat = "Bell"; OwnedArray<CatButton> catButtons; Viewport catVp; Component catRow;
        TextEditor search; Viewport vp; ListContent list;
        VButton import{"IMPORT"}, rescan{"RESCAN"}, exportB{"EXPORT BANK"}; int shown = 0;
        explicit SoundsPage(VelvetEditor::Impl& i) : im(i) {
            search.onFocusLost = [this] { repaint(); };
            catVp.setBounds(0, 82, W, 118); catVp.setViewedComponent(&catRow, false); catVp.setScrollBarsShown(false, true); catVp.setScrollBarThickness(4);
            addAndMakeVisible(catVp);
            search.setBounds(432 + 40, 214 + 11, 182 - 40 - 12, 20); addAndMakeVisible(search);
            search.setFont(dm(12)); search.setColour(TextEditor::backgroundColourId, Colours::transparentBlack); search.setColour(TextEditor::textColourId, TX);
            search.setColour(TextEditor::outlineColourId, Colours::transparentBlack); search.setColour(TextEditor::focusedOutlineColourId, Colours::transparentBlack); search.setColour(TextEditor::highlightedTextColourId, TX);
            search.setColour(TextEditor::highlightColourId, AC); search.setColour(CaretComponent::caretColourId, TX);
            search.setTextToShowWhenEmpty("Search sounds", MU); search.setIndents(0, 0); search.setBorder(BorderSize<int>(0)); search.setMultiLine(false); search.setScrollbarsShown(false);
            search.setJustification(Justification::centredLeft); search.addListener(this);
            search.onEscapeKey = [this] { search.clear(); search.giveAwayKeyboardFocus(); }; search.onReturnKey = [this] { search.giveAwayKeyboardFocus(); };
            for (auto* b : {&import, &rescan, &exportB}) addAndMakeVisible(*b);
            import.setBounds(626, 214, 72, 44); rescan.setBounds(706, 214, 76, 44); exportB.setBounds(790, 214, 98, 44);
            import.onClick = [this] { im.importDialog(); }; rescan.onClick = [this] { im.doRescan(true); }; exportB.onClick = [this] { im.exportDialog(); };
            vp.setBounds(0, 262, W, 274); vp.setViewedComponent(&list, false); vp.setScrollBarsShown(true, false); vp.setScrollBarThickness(6);
            addAndMakeVisible(vp); rebuildCats();
        }
        StringArray cats() const {
            StringArray c; for (int k = 0; k < kNumCats; ++k) c.add(kCats[k]);
            for (auto& x : im.proc.library.categories()) c.addIfNotAlreadyThere(x);
            return c;
        }
        void rebuildCats() {
            catButtons.clear(); const auto c = cats();
            if (!c.contains(cat)) cat = "All";
            const int n = c.size(); const float step = n <= 12 ? 72.73f : 76.f; const float x0 = n <= 12 ? 60.f : 48.f;
            for (int k = 0; k < n; ++k) { auto* b = catButtons.add(new CatButton(im, c[k])); catRow.addAndMakeVisible(b); b->setBounds(roundToInt(x0 + k * step) - 36, 3, 72, 100); }
            catRow.setSize(jmax(W, roundToInt(x0 + (n - 1) * step + 48)), 108);
            rebuild();
        }
        void textEditorTextChanged(TextEditor&) override { rebuild(); }
        bool match(int i) const {
            const auto& r = im.entry(i);
            if (cat == "Saved" && !favs().has(r.name)) return false;
            if (cat != "All" && cat != "Saved" && r.category != cat) return false;
            const String q = search.getText().trim();
            return q.isEmpty() || r.name.containsIgnoreCase(q) || r.character.containsIgnoreCase(q) || r.category.containsIgnoreCase(q) || r.bank.containsIgnoreCase(q);
        }
        void rebuild() {
            list.rows.clear(); int n = 0;
            for (int i = 0; i < im.proc.library.size(); ++i) if (match(i)) {
                auto* r = list.rows.add(new Row(im, i)); list.addAndMakeVisible(r);
                r->setBounds(32 + (n % 2) * 440, 8 + (n / 2) * 60, 416, 60); ++n;
            }
            shown = n; list.setSize(W, 8 + ((n + 1) / 2) * 60 + 8);
            repaint(); for (auto* b : catButtons) b->repaint();
        }
        void scrollToCurrent() {
            for (auto* r : list.rows) if (r->idx == im.proc.currentPreset()) { vp.setViewPosition(0, jmax(0, r->getY() - 8)); return; }
        }
        void paint(Graphics& g) override {
            line(g, 0, 202.5f, (float) W, 202.5f);
            String title = cat; while (title.length() > 4 && GlyphArrangement::getStringWidth(bitter(22), title) > 250) title = title.dropLastCharacters(3) + "..";
            const Font f = bitter(22); text(g, title, 32, 240, f, TX);
            const float tw = GlyphArrangement::getStringWidth(f, title);
            text(g, String(shown) + (shown == 1 ? " sound" : " sounds"), 32 + tw + 14, 240, dm(12), MU);
            auto box = Rectangle<float>(432.5f, 214.5f, 181.f, 43.f);
            g.setColour(SF); g.fillRoundedRectangle(box, 4.f);
            g.setColour(search.hasKeyboardFocus(true) ? B2 : BD); g.drawRoundedRectangle(box, 4.f, 1.f);
            g.setColour(MU); g.drawEllipse(447.f, 230.f, 12.f, 12.f, 1.5f); line(g, 457.5f, 241.5f, 462.5f, 246.5f, MU, 1.5f);
        }
    } sounds{*this};

    int countFor(const String& c) const {
        int n = 0;
        for (auto& r : proc.library.all())
            if (c == "All" || (c == "Saved" && favs().has(r.name)) || r.category == c) ++n;
        return n;
    }

    //---------------- files: SAVE, IMPORT, RESCAN, EXPORT BANK
    std::unique_ptr<FileChooser> chooser;
    void message(const String& title, const String& body) {
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::NoIcon, title, body, "OK", &ed);
    }
    void doRescan(bool tell) {
        proc.library.rescan(); sounds.rebuildCats(); presetChanged();
        if (tell) {
            String b = String(proc.library.size()) + " sounds found.";
            if (proc.library.problems().size() > 0) b << "\n\nCould not read:\n" << proc.library.problems().joinIntoString("\n");
            message("Rescan", b);
        }
    }
    void importDialog() {
        chooser = std::make_unique<FileChooser>("Import sounds (.velvet or .zip bank)", File::getSpecialLocation(File::userDesktopDirectory), "*.velvet;*.zip");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectMultipleItems,
            [this](const FileChooser& fc) {
                const auto files = fc.getResults(); if (files.isEmpty()) return;
                StringArray report; int n = 0;
                for (auto& f : files) n += proc.library.importFile(f, report);
                doRescan(false);
                String b = String(n) + (n == 1 ? " sound imported." : " sounds imported.");
                if (report.size() > 0) b << "\n\n" << report.joinIntoString("\n").substring(0, 1500);
                message("Import", b);
            });
    }
    void exportDialog() {
        chooser = std::make_unique<FileChooser>("Export your saved sounds as a bank", File::getSpecialLocation(File::userDesktopDirectory).getChildFile("My VELVET Bank.zip"), "*.zip");
        chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
            [this](const FileChooser& fc) {
                auto f = fc.getResult(); if (f == File()) return;
                f = f.withFileExtension("zip"); int count = 0;
                const auto r = proc.library.exportBank(f, f.getFileNameWithoutExtension(), count);
                message("Export bank", r.wasOk() ? String(count) + " sounds written to\n" + f.getFullPathName() : r.getErrorMessage());
            });
    }
    std::unique_ptr<AlertWindow> saveWin;
    void saveDialog() {
        saveWin = std::make_unique<AlertWindow>("Save sound", "Saved in Documents/VELVET/Presets", MessageBoxIconType::NoIcon, &ed);
        String nm = proc.presetName(); if (proc.currentPreset() >= 0 && entry(proc.currentPreset()).isFactory()) nm << " 2";
        saveWin->addTextEditor("name", nm, "Name");
        saveWin->addTextEditor("cat", proc.presetCategory(), "Category");
        saveWin->addTextEditor("char", proc.presetCharacter(), "Character");
        saveWin->addButton("SAVE", 1, KeyPress(KeyPress::returnKey)); saveWin->addButton("CANCEL", 0, KeyPress(KeyPress::escapeKey));
        saveWin->enterModalState(true, ModalCallbackFunction::create([this](int r) {
            if (r == 1 && saveWin) {
                const String n = saveWin->getTextEditorContents("name"), c = saveWin->getTextEditorContents("cat"), ch = saveWin->getTextEditorContents("char");
                File written; const auto res = proc.library.saveUser(n, c, ch, proc.readParams(), written);
                if (res.failed()) { message("Save", res.getErrorMessage()); }
                else {
                    doRescan(false);
                    const int i = proc.library.find(n.trim(), c.trim().isEmpty() ? String("User") : c.trim());
                    if (i >= 0) proc.loadPreset(i, false);
                    sounds.cat = proc.presetCategory(); sounds.rebuildCats(); presetChanged();
                }
            }
            saveWin.reset();
        }), false);
    }

    //---------------- EDIT
    struct Panel : Component {
        VelvetEditor::Impl& im; String title, sub; OwnedArray<Knob> knobs; std::function<float(float)> fn; std::function<void()> menu; HitArea typeHit;
        Panel(VelvetEditor::Impl& i, const String& t) : im(i), title(t) { addAndMakeVisible(typeHit); typeHit.setBounds(180, 8, 120, 30); typeHit.onClick = [this] { if (menu) menu(); }; typeHit.setVisible(false); }
        void add(const char* id, const char* lab, std::function<String(float)> f, int slot) {
            auto* k = knobs.add(new Knob(im.proc.apvts, id, lab, f)); addAndMakeVisible(k); k->centreAt(63.f + slot * 90, 135.f); k->onChange = [this] { repaint(0, 36, getWidth(), 70); };
        }
        void paint(Graphics& g) override {
            text(g, title, 24, 28, bitter(16), TX); text(g, sub, getWidth() - 24.f, 28, dm(12), MU, Justification::right);
            if (!fn) return;
            const float x = 24, y = 40, w = (float) getWidth() - 48, h = 58;
            line(g, x, y + h / 2, x + w, y + h / 2);
            std::vector<Point<float>> p;
            for (int i = 0; i <= (int) w; ++i) p.push_back({x + i, y + h / 2 - jlimit(-1.f, 1.f, fn(i / w)) * h * .46f});
            stroke(g, p);
        }
    };
    OwnedArray<Panel> panels; OwnedArray<ParamToggle> fxButtons;
    struct EditPage : Component {
        void paint(Graphics& g) override {
            line(g, 306.5f, 64, 306.5f, 464); line(g, 613.5f, 64, 613.5f, 464);
            line(g, 0, 264.5f, (float) W, 264.5f); line(g, 0, 464.5f, (float) W, 464.5f);
            text(g, "Effects", 24, 506, bitter(16), TX);
        }
    } editPage;
    static float waveShape(const velvet::WaveTables& wt, int w, float ph) {
        ph -= std::floor(ph);
        if (w == velvet::Glass || w == velvet::Metal) {
            static const float gr[4] = {1, 2.76f, 5.4f, 8.93f}, ga[4] = {1, .45f, .22f, .1f}, mr[5] = {1, 1.41f, 3.51f, 4.77f, 7.13f}, ma[5] = {1, .5f, .45f, .25f, .15f};
            float y = 0; const int n = w == velvet::Glass ? 4 : 5;
            for (int i = 0; i < n; ++i) y += (w == velvet::Glass ? ga[i] : ma[i]) * std::sin(2 * MathConstants<float>::pi * ph * (w == velvet::Glass ? gr[i] : mr[i]));
            return y / 1.8f * .8f;
        }
        if (w == velvet::Air) return .6f * std::sin(2 * MathConstants<float>::pi * ph) + .25f * std::sin(ph * 211.f) * std::sin(ph * 97.f);
        return wt.preview(w, ph) * .8f;
    }
    velvet::WaveTables wt;
    float pv(const char* id) const { return proc.apvts.getRawParameterValue(id)->load(); }

    void buildEdit() {
        auto& st = proc.apvts;
        wt.build(44100);
        auto mk = [&](int col, int row, const char* title) {
            auto* p = panels.add(new Panel(*this, title)); editPage.addAndMakeVisible(p);
            p->setBounds(col == 0 ? 0 : col == 1 ? 307 : 614, 64 + row * 200, 306, 200); return p;
        };
        auto waveMenu = [this](Panel* p, const char* id) {
            p->typeHit.setVisible(true);
            p->menu = [this, p, id] {
                PopupMenu m; auto* prm = proc.apvts.getParameter(id); const int cur = roundToInt(prm->convertFrom0to1(prm->getValue()));
                for (int i = 0; i < velvet::kNumWaves; ++i) m.addItem(i + 1, velvet::waveNames()[i], true, i == cur);
                m.showMenuAsync(PopupMenu::Options().withTargetComponent(&p->typeHit), [this, p, id](int r) {
                    if (r > 0) { auto* q = proc.apvts.getParameter(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1((float) (r - 1))); q->endChangeGesture(); p->repaint(); }
                });
            };
        };
        for (int o = 0; o < 2; ++o) {
            auto* p = mk(o, 0, o ? "Osc B" : "Osc A"); const String s = o ? "B" : "A";
            static const char* idsW[2] = {"waveA", "waveB"};
            p->add(o ? "posB" : "posA", "POSITION", fNum, 0); p->add(o ? "detB" : "detA", "DETUNE", fCt, 1); p->add(o ? "levB" : "levA", "LEVEL", fDb, 2);
            waveMenu(p, idsW[o]);
            p->fn = [this, o](float t) { return waveShape(wt, (int) pv(o ? "waveB" : "waveA"), t * 3.f); };
            for (auto* k : p->knobs) { auto prev = k->onChange; k->onChange = [p, prev] { p->sub = ""; if (prev) prev(); p->repaint(); }; }
        }
        { auto* p = mk(2, 0, "Sub and noise"); p->add("sub", "SUB", fDb, 0); p->add("noise", "NOISE", fDb, 1); p->add("glide", "GLIDE", fGlide, 2);
          p->fn = [this](float t) { const float s = velvet::dbToGain(pv("sub")), n = velvet::dbToGain(pv("noise")); return (.2f + .5f * s) * std::sin(t * MathConstants<float>::pi * 3) + (.04f + .5f * n) * std::sin(t * 211.f) * std::sin(t * 97.f); }; }
        { auto* p = mk(0, 1, "Filter"); p->sub = "Low-pass"; p->add("cutoff", "CUTOFF", fHz, 0); p->add("reso", "RESO", fPct, 1); p->add("drive", "DRIVE", fPct, 2);
          p->fn = [this](float t) {
              const float f = 20.f * std::pow(1000.f, t), fc = pv("cutoff"), q = .55f + pv("reso") * 8.f, r = f / fc;
              const float m = 1.f / std::sqrt((1 - r * r) * (1 - r * r) + (r / q) * (r / q));
              return .1f + jlimit(-40.f, 20.f, 20.f * std::log10(m)) / 40.f; }; }
        { auto* p = mk(1, 1, "Envelope"); p->sub = "Amp"; p->add("attack", "ATTACK", fTime, 0); p->add("decay", "DECAY", fTime, 1); p->add("release", "RELEASE", fTime, 2);
          p->fn = [this](float t) {
              auto nrm = [](float x) { return std::sqrt(jlimit(0.f, 4.f, x) / 4.f); };
              float a = .06f + .25f * nrm(pv("attack")), d = .1f + .3f * nrm(pv("decay")), s = .2f, r = .1f + .3f * nrm(pv("release")); const float tot = a + d + s + r;
              a /= tot; d /= tot; s /= tot; r /= tot; const float sus = pv("sustain"), lo = -.9f, hi = .85f, sl = lo + (hi - lo) * sus;
              if (t < a) return lo + (hi - lo) * t / a; if (t < a + d) return hi + (sl - hi) * (t - a) / d; if (t < a + d + s) return sl;
              return sl + (lo - sl) * (t - a - d - s) / r; }; }
        { auto* p = mk(2, 1, "LFO"); p->sub = "To cutoff"; p->add("lfoRate", "RATE", fDiv, 0); p->add("lfoDepth", "DEPTH", fPct, 1); p->add("lfoPhase", "PHASE", fNum, 2);
          p->fn = [this](float t) { return (.15f + .65f * pv("lfoDepth")) * std::sin(2 * MathConstants<float>::pi * (t * 2.f + pv("lfoPhase") / 360.f)); }; }
        const char* fxId[5] = {"chorus", "delay", "reverb", "dirt", "lofi"}; const char* fxLab[5] = {"CHORUS", "DELAY", "REVERB", "DIRT", "LO-FI"};
        for (int i = 0; i < 5; ++i) { auto* b = fxButtons.add(new ParamToggle(proc.apvts, fxId[i], fxLab[i])); editPage.addAndMakeVisible(b); b->setBounds(336 + i * 114, 478, 106, 44); }
        editPage.setBounds(0, 0, W, 536);
        for (auto* p : panels) { p->sub = p->sub; }
    }

    //---------------- state
    Keyboard keyboard;
    void step(int d) { const int n = proc.library.size(); const int c = jmax(0, proc.currentPreset()); proc.loadPreset((c + d + n) % n); presetChanged(); }
    void presetChanged() {
        header.repaint(); play.repaint(); sounds.repaint(); for (auto* r : sounds.list.rows) r->repaint(); for (auto* b : sounds.catButtons) b->repaint();
        for (auto* p : panels) p->repaint();
    }
    void updatePanelSubs() { if (panels.size() > 1) { panels[0]->sub = velvet::waveNames()[(int) pv("waveA")]; panels[1]->sub = velvet::waveNames()[(int) pv("waveB")]; } }

    Impl(VelvetProcessor& p, VelvetEditor& e) : proc(p), ed(e), keyboard(p.keyboardState) {
        buildEdit(); updatePanelSubs();
        { sounds.cat = proc.presetCategory(); sounds.rebuildCats(); sounds.scrollToCurrent(); }
        for (auto* c : std::initializer_list<Component*>{&play, &sounds, &editPage}) { ed.addChildComponent(c); }
        play.setBounds(0, 0, W, 536); sounds.setBounds(0, 0, W, 536);
        ed.addAndMakeVisible(header); header.setBounds(0, 0, W, 65);
        ed.addAndMakeVisible(keyboard); keyboard.setBounds(0, 536, W, 84);
    }
};

//==============================================================================
VelvetEditor::VelvetEditor(VelvetProcessor& p)
    : AudioProcessorEditor(&p), laf(std::make_unique<LookAndFeel_V4>()), proc(p) {
    laf->setColour(PopupMenu::backgroundColourId, SF); laf->setColour(PopupMenu::textColourId, TX);
    laf->setColour(PopupMenu::highlightedBackgroundColourId, AC); laf->setColour(PopupMenu::highlightedTextColourId, TX);
    laf->setColour(ScrollBar::thumbColourId, B2); laf->setColour(ScrollBar::backgroundColourId, Colours::transparentBlack);
    laf->setColour(AlertWindow::backgroundColourId, SF); laf->setColour(AlertWindow::textColourId, TX); laf->setColour(AlertWindow::outlineColourId, BD);
    laf->setColour(TextEditor::backgroundColourId, BG); laf->setColour(TextEditor::textColourId, TX); laf->setColour(TextEditor::outlineColourId, BD);
    laf->setColour(TextEditor::focusedOutlineColourId, B2); laf->setColour(TextEditor::highlightColourId, AC);
    laf->setColour(TextButton::buttonColourId, SF); laf->setColour(TextButton::textColourOffId, TX); laf->setColour(ComboBox::outlineColourId, BD);
    laf->setColour(ResizableWindow::backgroundColourId, SF); laf->setColour(Label::textColourId, MU);
    laf->setDefaultSansSerifTypeface(fonts().dmMed);
    setLookAndFeel(laf.get());
    impl = std::make_unique<Impl>(p, *this);
    constrainer.setFixedAspectRatio((double) W / H); constrainer.setSizeLimits(690, 465, 1380, 930);
    setConstrainer(&constrainer); setResizable(true, false);
    setSize(W, H);
    showPage(0);
    startTimerHz(30);
}

VelvetEditor::~VelvetEditor() { stopTimer(); setLookAndFeel(nullptr); }

void VelvetEditor::paint(Graphics& g) { g.fillAll(BG); }

void VelvetEditor::resized() {
    const float s = getWidth() / (float) W;
    const auto t = AffineTransform::scale(s);
    for (auto* c : getChildren()) { c->setTransform(t); }
}

void VelvetEditor::showPage(int page) {
    impl->play.setVisible(page == 0); impl->sounds.setVisible(page == 1); impl->editPage.setVisible(page == 2);
    impl->header.play.setOn(page == 0); impl->header.sounds.setOn(page == 1); impl->header.edit.setOn(page == 2);
    impl->updatePanelSubs(); repaint();
}

void VelvetEditor::timerCallback() {
    const int p = proc.presetSerial.load();
    if (p != lastPreset) { lastPreset = p; impl->presetChanged(); }
    impl->updatePanelSubs();
    impl->keyboard.refresh();
    if (impl->play.isVisible()) impl->play.sphere.update(proc.outLevel.load(), 1.f / 30.f);
}
