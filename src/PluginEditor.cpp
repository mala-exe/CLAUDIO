#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>

using namespace vocalai;
using juce::Colour;
using juce::Graphics;
using juce::Rectangle;

namespace
{
const Colour cBg { 0xff151416 }, cPanel { 0xff1f1d21 }, cText { 0xffece8df }, cMuted { 0xffa29d95 },
    cLine { 0xff302e33 }, cLine2 { 0xff38353c }, cDisplay { 0xff0f0e10 }, cAccent { 0xffff7a4d },
    cAside { 0xff1a191c }, cChain { 0xff1c1a1e }, cSel { 0xff2c2a30 }, cLedOff { 0xff45414a },
    cMeter { 0xffb9b4aa }, cMeterBg { 0xff232125 }, cWave { 0xff5d5963 }, cGrey { 0xff8f8a83 },
    cHigh { 0xfff0a35e }, cDone { 0xff8fc7a4 }, cKnobRing { 0xff38353c }, cKnobBody { 0xff2c2a30 },
    cKnobFace { 0xff343138 }, cBtnLine { 0xff4a464f };

struct Fonts
{
    static juce::Typeface::Ptr face (const char* d, int n) { return juce::Typeface::createSystemTypefaceFor (d, (size_t) n); }
    static juce::Font sans (float px, bool semi = false, float kern = 0.0f)
    {
        static auto reg = face (BinaryData::InstrumentSansRegular_ttf, BinaryData::InstrumentSansRegular_ttfSize);
        static auto bold = face (BinaryData::InstrumentSansSemiBold_ttf, BinaryData::InstrumentSansSemiBold_ttfSize);
        return juce::Font (juce::FontOptions (semi ? bold : reg).withPointHeight (px).withKerningFactor (kern));
    }
    static juce::Font mono (float px)
    {
        static auto reg = face (BinaryData::PlexMonoRegular_ttf, BinaryData::PlexMonoRegular_ttfSize);
        return juce::Font (juce::FontOptions (reg).withPointHeight (px));
    }
};

float textWidth (const juce::Font& f, const juce::String& s)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, s, 0, 0);
    return ga.getBoundingBox (0, -1, false).getWidth();
}

// ---------------------------------------------------------------- look and feel
struct LNF : juce::LookAndFeel_V4
{
    LNF()
    {
        setColour (juce::PopupMenu::backgroundColourId, cPanel);
        setColour (juce::PopupMenu::textColourId, cText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, cSel);
        setColour (juce::PopupMenu::highlightedTextColourId, cText);
        setColour (juce::ComboBox::textColourId, cText);
    }
    juce::Font getPopupMenuFont() override { return Fonts::sans (13); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return Fonts::sans (13); }
    void drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (cPanel);   g.fillRoundedRectangle (r, 4.0f);
        g.setColour (cLine2);   g.drawRoundedRectangle (r, 4.0f, 1.0f);
        juce::Path p;
        const float cx = (float) w - 16.0f, cy = (float) h * 0.5f;
        p.startNewSubPath (cx - 4, cy - 2); p.lineTo (cx, cy + 2); p.lineTo (cx + 4, cy - 2);
        g.setColour (cText); g.strokePath (p, juce::PathStrokeType (1.5f));
    }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override
    {
        l.setBounds (8, 1, b.getWidth() - 30, b.getHeight() - 2);
        l.setFont (getComboBoxFont (b));
    }
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override
    {
        const float cx = x + w * 0.5f, cy = y + h * 0.5f;
        auto ang = [&] (float t) { return a0 + t * (a1 - a0); };
        juce::Path track, val;
        track.addCentredArc (cx, cy, 30, 30, 0, a0, a1, true);
        g.setColour (cKnobRing); g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
        if (pos > 0.001f)
        {
            val.addCentredArc (cx, cy, 30, 30, 0, a0, ang (pos), true);
            g.setColour (cAccent); g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
        }
        g.setColour (cKnobBody); g.fillEllipse (cx - 23, cy - 23, 46, 46);
        g.setColour (cDisplay);  g.drawEllipse (cx - 24, cy - 24, 48, 48, 2.0f);
        g.setColour (cKnobFace); g.fillEllipse (cx - 18, cy - 18, 36, 36);
        const float a = ang (pos), s = std::sin (a), c = -std::cos (a);
        g.setColour (cText);
        g.drawLine (cx + s * 9, cy + c * 9, cx + s * 21, cy + c * 21, 2.5f);
    }
};

// ---------------------------------------------------------------- flat button
struct Btn : juce::Button
{
    juce::String text;
    juce::Font font = Fonts::sans (13);
    Colour fill = Colour (0x00000000), fg = cText, line = cLine2;
    float radius = 4.0f;
    juce::Justification just = juce::Justification::centred;
    bool circle = false;
    float lineWidth = 1.0f;

    Btn() : juce::Button ({}) { setMouseClickGrabsKeyboardFocus (false); setWantsKeyboardFocus (true); }
    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        auto body = r.reduced (lineWidth * 0.5f);
        auto f = fill;
        if (over || down) f = f.getAlpha() == 0 ? Colour (0x1affffff) : f.brighter (0.15f);
        g.setColour (f);
        if (circle) g.fillEllipse (body); else g.fillRoundedRectangle (body, radius);
        if (line.getAlpha() > 0)
        {
            g.setColour (line);
            if (circle) g.drawEllipse (body, lineWidth); else g.drawRoundedRectangle (body, radius, lineWidth);
        }
        g.setColour (isEnabled() ? fg : fg.withAlpha (0.4f));
        g.setFont (font);
        g.drawText (text, getLocalBounds().reduced (just == juce::Justification::centred ? 0 : 1, 0), just, false);
        if (hasKeyboardFocus (true))
        {
            g.setColour (cText);
            if (circle) g.drawEllipse (r.expanded (2).reduced (1), 2.0f);
            else g.drawRoundedRectangle (r.expanded (2).reduced (1), radius + 2, 2.0f);
        }
    }
};

// ---------------------------------------------------------------- level meter
struct Meter : juce::Component
{
    float level = 0.0f; // 0..1 (display)
    juce::String name;
    void feed (float peak)
    {
        const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
        const float t = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        level = t > level ? t : level * 0.88f;
        repaint();
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds();
        auto label = b.removeFromBottom (16);
        auto bar = b.withSizeKeepingCentre (8, b.getHeight()).withTrimmedBottom (0).toFloat();
        g.setColour (cMeterBg); g.fillRect (bar);
        g.setColour (cMeter);   g.fillRect (bar.withTop (bar.getBottom() - bar.getHeight() * level));
        g.setColour (cMuted); g.setFont (Fonts::mono (10));
        g.drawText (name, label, juce::Justification::centred);
    }
};

// ---------------------------------------------------------------- chain button
struct ModuleButton : juce::Button
{
    bool selected = false, on = false;
    juce::String name;
    ModuleButton() : juce::Button ({}) { setMouseClickGrabsKeyboardFocus (false); setWantsKeyboardFocus (true); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        auto bg = selected ? cSel : cChain;
        g.setColour (over ? bg.brighter (0.12f) : bg); g.fillRoundedRectangle (r, 4);
        g.setColour (selected ? cGrey : cLine); g.drawRoundedRectangle (r, 4, 1);
        g.setColour (on ? cAccent : cLedOff);
        g.fillRect (Rectangle<float> (getWidth() * 0.5f - 8, 12.0f, 16.0f, 3.0f));
        g.setColour (on ? cText : cMuted);
        g.setFont (Fonts::sans (11, true, 0.04f));
        g.drawText (name, getLocalBounds().withTrimmedTop (18), juce::Justification::centredTop, false);
        if (hasKeyboardFocus (true))
        {
            g.setColour (cText);
            g.drawRoundedRectangle (getLocalBounds().toFloat().expanded (2).reduced (1), 6, 2);
        }
    }
};

// ---------------------------------------------------------------- knob view
struct KnobView : juce::Component
{
    juce::Slider slider;
    juce::RangedAudioParameter* p = nullptr;
    juce::String label;
    std::unique_ptr<juce::SliderParameterAttachment> att;
    bool dim = false;

    KnobView()
    {
        slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity (143);
        slider.setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
        slider.setWantsKeyboardFocus (true);
        slider.setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (slider);
    }
    void bind (juce::RangedAudioParameter* param, const juce::String& lbl)
    {
        att.reset();
        p = param; label = lbl;
        slider.setTitle (lbl);
        att = std::make_unique<juce::SliderParameterAttachment> (*param, slider, nullptr);
        setVisible (true);
    }
    void resized() override { slider.setBounds ((getWidth() - 68) / 2, 0, 68, 68); }
    void paint (Graphics& g) override
    {
        g.setOpacity (1.0f);
        g.setColour (cMuted); g.setFont (Fonts::sans (11));
        g.drawText (label, 0, 72, getWidth(), 14, juce::Justification::centred);
        g.setColour (cText); g.setFont (Fonts::mono (11));
        if (p != nullptr) g.drawText (p->getText (p->getValue(), 0), 0, 90, getWidth(), 14, juce::Justification::centred);
    }
};

// ---------------------------------------------------------------- demo data for TO FIX (phase 1 placeholder)
struct DemoIssue { const char* title; const char* detail; const char* sev; int mod; std::array<float, 4> pos; };
const DemoIssue kIssues[4] = {
    { "Harsh S", "Sharp peaks around 7 kHz.", "HIGH", 2, { 62, 66, 55, 0 } },
    { "Muddy lows", "Build-up between 200 and 350 Hz.", "MEDIUM", 1, { 48, 24, 60, 54 } },
    { "Uneven volume", "Quiet words drop about 9 dB.", "MEDIUM", 3, { 38, 45, 28, 42 } },
    { "Off pitch", "Long notes drift flat.", "LOW", 0, { 55, 70, 35, 0 } },
};
} // namespace

// ================================================================= Impl
struct VocalAIEditor::Impl : private juce::Timer, private juce::Slider::Listener
{
    Impl (VocalAIEditor& e, VocalAIProcessor& p) : ed (e), proc (p)
    {
        ed.setLookAndFeel (&lnf);

        // header
        preset.addItemList ({ "Clean Lead", "Dark Trap", "Airy", "Phone" }, 1);
        preset.setSelectedItemIndex (proc.currentPreset(), juce::dontSendNotification);
        preset.setTitle ("Preset");
        preset.onChange = [this] { proc.pushUndo(); proc.applyPreset (preset.getSelectedItemIndex()); };
        ed.addAndMakeVisible (preset);

        for (auto* b : { &abBtn, &undoBtn, &bypassBtn }) { ed.addAndMakeVisible (b); }
        abBtn.font = Fonts::mono (13);
        abBtn.onClick = [this] { proc.toggleAB(); };
        undoBtn.text = "Undo";   undoBtn.onClick = [this] { proc.undo(); preset.setSelectedItemIndex (proc.currentPreset(), juce::dontSendNotification); };
        bypassBtn.text = "Bypass";
        bypassBtn.onClick = [this] { proc.pushUndo(); bypassParam()->beginChangeGesture(); bypassParam()->setValueNotifyingHost (proc.isBypassed() ? 0.0f : 1.0f); bypassParam()->endChangeGesture(); };

        for (auto* m : { &inMeter, &outMeter }) ed.addAndMakeVisible (m);
        inMeter.name = "IN"; outMeter.name = "OUT";

        // display
        analyzeBtn.fill = cText; analyzeBtn.fg = cBg; analyzeBtn.line = Colour (0x00000000);
        analyzeBtn.font = Fonts::sans (13, true);
        analyzeBtn.onClick = [this] { startAnalyze(); };
        ed.addAndMakeVisible (analyzeBtn);
        keyBtn.font = Fonts::mono (12); keyBtn.just = juce::Justification::centredRight; keyBtn.line = Colour (0x00000000);
        keyBtn.setTitle ("Key and scale");
        keyBtn.onClick = [this] { showKeyMenu(); };
        ed.addAndMakeVisible (keyBtn);

        // chain
        for (int m = 0; m < kNumModules; ++m)
        {
            chain[(size_t) m].name = kModules[(size_t) m].name;
            chain[(size_t) m].setTitle (kModules[(size_t) m].name);
            chain[(size_t) m].onClick = [this, m] { select (m); };
            ed.addAndMakeVisible (chain[(size_t) m]);
        }

        // knob panel
        powerBtn.line = cBtnLine;
        powerBtn.onClick = [this] { proc.pushUndo(); proc.setModuleOn (sel, ! proc.isModuleOn (sel)); };
        ed.addAndMakeVisible (powerBtn);
        for (auto& k : knobs) { ed.addAndMakeVisible (k); k.slider.addListener (this); }

        // talk
        talkBtn.circle = true; talkBtn.line = cAccent; talkBtn.lineWidth = 2.0f;
        talkBtn.font = Fonts::sans (16, true, 0.1f); talkBtn.text = "TALK";
        talkBtn.setTitle ("Hold to talk");
        talkBtn.onStateChange = [this] { talkChanged(); };
        talkBtn.setTriggeredOnMouseDown (false);
        ed.addAndMakeVisible (talkBtn);

        // fix column
        fixAll.fill = cAccent; fixAll.fg = cBg; fixAll.line = Colour (0x00000000);
        fixAll.font = Fonts::sans (13, true); fixAll.text = "Fix all";
        fixAll.onClick = [this]
        {
            proc.pushUndo();
            for (int i = 0; i < 4; ++i) if (! (proc.fixedMask & (1u << i))) applyIssue (i);
        };
        ed.addAndMakeVisible (fixAll);
        for (int i = 0; i < 4; ++i)
        {
            fixBtn[(size_t) i].font = Fonts::sans (13, true);
            fixBtn[(size_t) i].onClick = [this, i] { proc.pushUndo(); applyIssue (i); };
            ed.addChildComponent (fixBtn[(size_t) i]);
        }

        select (3);
        startTimerHz (30);
    }

    ~Impl() override { stopTimer(); ed.setLookAndFeel (nullptr); }

    juce::AudioParameterBool* bypassParam() { return dynamic_cast<juce::AudioParameterBool*> (proc.param ("bypass")); }

    void sliderDragStarted (juce::Slider*) override { proc.pushUndo(); }
    void sliderValueChanged (juce::Slider*) override {}

    void select (int m)
    {
        sel = m;
        const auto& md = kModules[(size_t) m];
        for (int k = 0; k < 4; ++k)
        {
            if (k < md.numKnobs) knobs[(size_t) k].bind (proc.param (knobParamId (m, k)), md.knobs[(size_t) k].label);
            else { knobs[(size_t) k].att.reset(); knobs[(size_t) k].p = nullptr; knobs[(size_t) k].setVisible (false); }
        }
        layoutKnobs();
        ed.repaint();
    }

    void applyIssue (int i)
    {
        const auto& is = kIssues[i];
        proc.setModuleValues (is.mod, is.pos);
        proc.setModuleOn (is.mod, true);
        proc.fixedMask |= 1u << i;
        select (is.mod);
    }

    void startAnalyze()
    {
        analyzing = true; analyzed = false; progress = 0; proc.fixedMask = 0;
        t0 = juce::Time::getMillisecondCounterHiRes();
    }

    void showKeyMenu()
    {
        juce::PopupMenu menu;
        for (int i = 0; i < 12; ++i)
        {
            menu.addItem (100 + i, juce::String (kNoteNames[i]), true, proc.keyKnown && (int) std::lround (proc.getNorm ("key") * 11.0f) == i);
        }
        menu.addSeparator();
        menu.addItem (200, "major", true, proc.keyKnown && proc.getNorm ("scale") < 0.5f);
        menu.addItem (201, "minor", true, proc.keyKnown && proc.getNorm ("scale") > 0.5f);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&keyBtn), [this] (int r)
        {
            if (r >= 100 && r < 112) { proc.setNorm ("key", (float) (r - 100) / 11.0f); proc.keyKnown = true; }
            else if (r == 200) { proc.setNorm ("scale", 0.0f); proc.keyKnown = true; }
            else if (r == 201) { proc.setNorm ("scale", 1.0f); proc.keyKnown = true; }
        });
    }

    juce::String keyText() const
    {
        if (! proc.keyKnown) return "KEY not detected";
        const int k = (int) std::lround (proc.getNorm ("key") * 11.0f);
        return juce::String ("KEY ") + kNoteNames[juce::jlimit (0, 11, k)] + (proc.getNorm ("scale") > 0.5f ? " minor" : " major");
    }

    void talkChanged()
    {
        const bool down = talkBtn.isDown() || spaceHeld;
        if (down == listening) return;
        listening = down;
        if (listening) { heard = ""; action = ""; }
        else { heard = "Voice control is not connected yet."; action = "It arrives in a later version."; }
        ed.repaint();
    }

    void timerCallback() override
    {
        inMeter.feed (proc.takeInPeak());
        outMeter.feed (proc.takeOutPeak());
        if (analyzing)
        {
            progress = (float) juce::jmin (100.0, (juce::Time::getMillisecondCounterHiRes() - t0) / 120.0); // 12 s
            if (progress >= 100.0f) { analyzing = false; analyzed = true; progress = 0; proc.keyKnown = true; proc.setNorm ("key", 6.0f / 11.0f); proc.setNorm ("scale", 1.0f); }
        }
        refresh();
        ed.repaint();
    }

    void refresh()
    {
        const bool byp = proc.isBypassed();
        for (int m = 0; m < kNumModules; ++m)
        {
            auto& b = chain[(size_t) m];
            const bool on = proc.isModuleOn (m) && ! byp;
            if (b.selected != (m == sel) || b.on != on) { b.selected = (m == sel); b.on = on; b.repaint(); }
        }
        const bool on = proc.isModuleOn (sel);
        powerBtn.text = on ? "On" : "Off";
        for (auto& k : knobs) k.setAlpha (on ? 1.0f : 0.5f);
        abBtn.text = juce::String ("A/B: ") + proc.abSlot();
        undoBtn.setEnabled (proc.canUndo());
        bypassBtn.fill = byp ? cText : Colour (0x00000000);
        bypassBtn.fg = byp ? cBg : cText;
        analyzeBtn.setEnabled (! analyzing);
        analyzeBtn.text = analyzing ? "Listening" : analyzed ? "Analyze again" : "Analyze";
        keyBtn.text = keyText();
        talkBtn.fill = listening ? cAccent : Colour (0x00000000);
        talkBtn.fg = listening ? cBg : cText;
        if (preset.getSelectedItemIndex() != proc.currentPreset()) preset.setSelectedItemIndex (proc.currentPreset(), juce::dontSendNotification);

        int open = 0;
        for (int i = 0; i < 4; ++i)
        {
            const bool done = (proc.fixedMask & (1u << i)) != 0;
            if (! done) ++open;
            auto& b = fixBtn[(size_t) i];
            b.setVisible (analyzed);
            b.text = done ? "Done" : "Fix";
            b.setEnabled (! done);
            b.line = done ? cLine : cGrey;
        }
        openCount = analyzed ? open : 0;
        fixAll.setEnabled (analyzed && open > 0);
    }

    // ----------------------------------------------------------- layout
    static constexpr int kHeader = 52, kBodyY = 52;
    Rectangle<int> displayR { 44, 64, 568, 212 }, chainR { 44, 286, 568, 48 }, panelR { 44, 344, 568, 134 },
        talkR { 44, 488, 568, 120 }, asideR { 656, 52, 264, 568 };

    void layout()
    {
        auto& f = ed;
        (void) f;
        // header
        const auto titleFont = Fonts::sans (15, true, 0.14f);
        const int titleW = (int) std::ceil (textWidth (titleFont, "VOCAL AI") + 0.14f * 15);
        (void) titleW;
        preset.setBounds (129, 10, 170, 32);
        int x = 920 - 14;
        auto place = [&] (Btn& b, const juce::Font& font, const juce::String& sample)
        {
            const int w = (int) std::ceil (textWidth (font, sample)) + 26;
            x -= w; b.setBounds (x, 10, w, 32); x -= 10;
        };
        bypassBtn.font = Fonts::sans (13); undoBtn.font = Fonts::sans (13);
        place (bypassBtn, bypassBtn.font, "Bypass");
        place (undoBtn, undoBtn.font, "Undo");
        place (abBtn, abBtn.font, "A/B: A");

        inMeter.setBounds (12, 64, 22, 544);
        outMeter.setBounds (622 + 0, 64, 22, 544);

        analyzeBtn.setBounds (displayR.getX() + 9, displayR.getY() + 9, 120, 32);
        keyBtn.setBounds (displayR.getRight() - 1 - 8 - 150, displayR.getY() + 9, 150, 32);

        const float w = (568.0f - 24.0f) / 7.0f;
        for (int m = 0; m < kNumModules; ++m)
            chain[(size_t) m].setBounds (chainR.getX() + (int) std::round ((w + 4) * m), chainR.getY(),
                                         (int) std::round ((w + 4) * (m + 1) - 4) - (int) std::round ((w + 4) * m), 48);

        powerBtn.setBounds (panelR.getX() + 15, panelR.getY() + 38 + 27, 76, 32);
        layoutKnobs();

        talkBtn.setBounds (talkR.getX(), talkR.getY() + 8, 104, 104);

        auto a = asideR;
        fixAll.setBounds (a.getX() + 16, a.getBottom() - 12 - 44, 232, 44);
        for (int i = 0; i < 4; ++i)
            fixBtn[(size_t) i].setBounds (a.getRight() - 16 - 60, rowTop (i) + (rowH (i) - 44) / 2, 60, 44);
    }
    static constexpr int kDetailW = 162;
    int detailLines (int i) const { return textWidth (Fonts::sans (12), kIssues[i].detail) > kDetailW ? 2 : 1; }
    int rowH (int i) const { return 14 + 18 + 4 + detailLines (i) * 17 + 4 + 13 + 14; }
    int rowTop (int i) const { int y = asideR.getY() + 49; for (int k = 0; k < i; ++k) y += rowH (k); return y; }

    void layoutKnobs()
    {
        const auto& md = kModules[(size_t) sel];
        const int n = md.numKnobs;
        const int regionX = panelR.getX() + 1 + 14 + 120, regionW = 568 - 2 - 28 - 120;
        const float gap = (regionW - 92.0f * n) / n;
        for (int k = 0; k < n; ++k)
            knobs[(size_t) k].setBounds (regionX + (int) std::round (gap * 0.5f + k * (92 + gap)), panelR.getY() + 15, 92, 104);
    }

    // ----------------------------------------------------------- painting
    void paintAll (Graphics& g)
    {
        g.fillAll (cBg);
        // header
        g.setColour (cLine); g.fillRect (0, 51, 920, 1);
        g.setColour (cText); g.setFont (Fonts::sans (15, true, 0.14f));
        g.drawText ("VOCAL AI", 14, 0, 140, 52, juce::Justification::centredLeft, false);

        paintDisplay (g);
        paintPanel (g);
        paintTalk (g);
        paintAside (g);
    }

    juce::Path wavePath() const
    {
        juce::Path p;
        for (int x = 4; x < 566; x += 5)
        {
            const double e = std::max (0.08, std::abs (std::sin (x / 47.0)) * (0.55 + 0.45 * std::abs (std::sin (x / 13.7))));
            const double h = e * 52 * (0.6 + 0.4 * std::abs (std::sin (x * 1.9)));
            p.startNewSubPath ((float) x, (float) (78 - h));
            p.lineTo ((float) x, (float) (78 + h));
        }
        return p;
    }

    void paintDisplay (Graphics& g)
    {
        auto r = displayR.toFloat();
        g.setColour (cDisplay); g.fillRoundedRectangle (r, 6);
        {
            Graphics::ScopedSaveState ss (g);
            juce::Path clip; clip.addRoundedRectangle (r.reduced (1), 5);
            g.reduceClipRegion (clip);
            g.setColour (cMeterBg); g.fillRect (displayR.getX() + 1, displayR.getY() + 49, 566, 1);
            g.setColour (Colour (0xff1c1a1e)); g.fillRect (displayR.getX() + 1, displayR.getY() + 50, 566, 3);
            if (analyzing) { g.setColour (cAccent); g.fillRect (displayR.getX() + 1, displayR.getY() + 50, (int) std::round (566 * progress / 100.0f), 3); }

            g.setOrigin (displayR.getX() + 1, displayR.getY() + 53);
            g.setColour (cMeterBg);
            for (int y : { 41, 82, 123 }) g.fillRect (0, y, 566, 1);
            for (int x : { 94, 188, 283, 377, 472 }) g.fillRect (x, 0, 1, 164);
            g.setColour (cWave); g.strokePath (wavePath(), juce::PathStrokeType (2.0f));
            g.setColour (cAccent); g.strokePath (eqPath(), juce::PathStrokeType (2.0f));
            g.setColour (cGrey); g.setFont (Fonts::mono (10));
            g.drawText ("80", 6, 148, 40, 12, juce::Justification::left, false);
            g.drawText ("500", 192, 148, 40, 12, juce::Justification::left, false);
            g.drawText ("3k", 381, 148, 40, 12, juce::Justification::left, false);
            g.drawText ("12k", 536, 148, 40, 12, juce::Justification::left, false);
        }
        g.setColour (cLine); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1);
        g.setColour (cMuted); g.setFont (Fonts::sans (13));
        const juce::String hint = analyzing ? "Keep singing" : analyzed ? "12 s analyzed (demo data)" : "Takes 12 seconds";
        g.drawText (hint, displayR.getX() + 9 + 120 + 12, displayR.getY() + 9, 250, 32, juce::Justification::centredLeft, false);
    }

    juce::Path eqPath() const
    {
        const bool eqOn = proc.isModuleOn (1) && ! proc.isBypassed(), dsOn = proc.isModuleOn (2) && ! proc.isBypassed();
        float q[4] = { 0, 50, 50, 50 };
        if (eqOn) for (int k = 0; k < 4; ++k) q[k] = proc.getNorm (knobParamId (1, k)) * 100.0f;
        const float ds = dsOn ? proc.getNorm (knobParamId (2, 0)) * 100.0f : 0.0f;
        juce::Path p;
        for (int x = 0; x <= 566; x += 4)
        {
            auto gs = [x] (float a, float w) { return std::exp (-std::pow ((x - a) / w, 2.0f)); };
            const float cut = q[0] * 1.3f;
            float y = 82 - ((q[1] - 50) * 1.1f * gs (140, 55)) - ((q[2] - 50) * 0.9f * gs (370, 60))
                      - ((q[3] - 50) * 0.9f / (1 + std::exp (-(x - 480) / 22.0f))) + ds * 0.55f * gs (440, 20);
            if (x < cut) y += std::pow ((cut - x) / 14.0f, 2.0f) * 6;
            y = std::min (170.0f, y);
            if (x == 0) p.startNewSubPath (0, y); else p.lineTo ((float) x, y);
        }
        return p;
    }

    void paintPanel (Graphics& g)
    {
        auto r = panelR.toFloat();
        g.setColour (cPanel); g.fillRoundedRectangle (r, 6);
        g.setColour (cLine);  g.drawRoundedRectangle (r.reduced (0.5f), 6, 1);
        g.setColour (cText);  g.setFont (Fonts::sans (14, true));
        g.drawText (kModules[(size_t) sel].name, panelR.getX() + 15, panelR.getY() + 38, 120, 18, juce::Justification::centredLeft, false);
    }

    void paintTalk (Graphics& g)
    {
        auto t = Rectangle<int> (talkR.getX() + 104 + 16, talkR.getY() + 8, 568 - 104 - 16, 104);
        g.setColour (cLine); g.fillRect (t.getX(), t.getY(), t.getWidth(), 1); g.fillRect (t.getX(), t.getBottom() - 1, t.getWidth(), 1);
        const int total = listening ? 14 + 8 + 20 + 8 + 20 + 8 + 18 : 14 + 8 + 20 + 8 + 18;
        int y = t.getY() + (t.getHeight() - total) / 2;
        g.setColour (cMuted); g.setFont (Fonts::mono (11));
        g.drawText (listening ? "LISTENING, RELEASE WHEN DONE" : "HOLD TO TALK", t.getX(), y, t.getWidth(), 14, juce::Justification::centredLeft, false);
        y += 22;
        g.setColour (cText); g.setFont (Fonts::sans (16));
        g.drawText (heard.isEmpty() && ! listening ? juce::String ("Hold the button and say what you want.") : heard, t.getX(), y, t.getWidth(), 20, juce::Justification::centredLeft, false);
        y += 28;
        if (listening)
        {
            const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
            g.setColour (cAccent);
            for (int n = 0; n < 30; ++n)
            {
                const float h = (float) (6 + ((n * 7) % 13));
                const double d = 0.45 + ((n * 5) % 7) / 10.0;
                const float s = 0.66f + 0.34f * (float) (0.5 + 0.5 * std::sin (now * 6.283 / d));
                g.fillRect ((float) (t.getX() + n * 6), (float) y + (20 - h * s) * 0.5f, 3.0f, h * s);
            }
            y += 28;
        }
        g.setColour (cMeter); g.setFont (Fonts::sans (13));
        g.drawText (action.isEmpty() && heard.isEmpty() && ! listening ? juce::String ("Example: \"the S is too harsh, fix it\"") : action,
                    t.getX(), y, t.getWidth(), 18, juce::Justification::centredLeft, false);
    }

    void paintAside (Graphics& g)
    {
        g.setColour (cAside); g.fillRect (asideR);
        g.setColour (cLine);  g.fillRect (asideR.getX(), asideR.getY(), 1, asideR.getHeight());
        g.setColour (cText);  g.setFont (Fonts::sans (13, true, 0.12f));
        g.drawText ("TO FIX", asideR.getX() + 16, asideR.getY() + 14, 120, 18, juce::Justification::centredLeft, false);
        g.setColour (cMuted); g.setFont (Fonts::mono (11));
        g.drawText (analyzed ? juce::String (openCount) + " open" : juce::String(), asideR.getRight() - 16 - 100, asideR.getY() + 14, 100, 18, juce::Justification::centredRight, false);
        g.setColour (cLine);  g.fillRect (asideR.getX() + 1, asideR.getY() + 48, asideR.getWidth() - 1, 1);
        if (! analyzed)
        {
            g.setColour (cMuted); g.setFont (Fonts::sans (13));
            g.drawFittedText ("Press Analyze and sing for a few seconds. Problems found in your voice show up here.",
                              asideR.getX() + 16, asideR.getY() + 49 + 24, asideR.getWidth() - 32, 90, juce::Justification::topLeft, 5);
            return;
        }
        for (int i = 0; i < 4; ++i)
        {
            const bool done = (proc.fixedMask & (1u << i)) != 0;
            const int y = rowTop (i), x = asideR.getX() + 16, w = asideR.getWidth() - 32 - 60 - 10;
            g.setColour (cLine); g.fillRect (asideR.getX() + 1, y + rowH (i) - 1, asideR.getWidth() - 1, 1);
            g.setColour (cText); g.setFont (Fonts::sans (14, true));
            g.drawText (kIssues[i].title, x, y + 14, w, 18, juce::Justification::centredLeft, false);
            g.setColour (cMuted); g.setFont (Fonts::sans (12));
            g.drawFittedText (kIssues[i].detail, x, y + 36, w, detailLines (i) * 17, juce::Justification::topLeft, 2);
            g.setColour (done ? cDone : juce::String (kIssues[i].sev) == "HIGH" ? cHigh : cMuted); g.setFont (Fonts::mono (10));
            g.drawText (done ? "FIXED" : kIssues[i].sev, x, y + 36 + detailLines (i) * 17 + 4, w, 14, juce::Justification::centredLeft, false);
        }
    }

    // ----------------------------------------------------------- members
    VocalAIEditor& ed;
    VocalAIProcessor& proc;
    LNF lnf;
    juce::ComboBox preset;
    Btn abBtn, undoBtn, bypassBtn, analyzeBtn, keyBtn, powerBtn, fixAll;
    struct Talk : Btn
    {
        std::function<void()> onSpace; bool spaceDown = false;
        bool keyStateChanged (bool) override
        {
            const bool d = juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey);
            if (d != spaceDown) { spaceDown = d; if (onSpace) onSpace(); return true; }
            return Btn::keyStateChanged (true);
        }
    } talkBtn;
    bool spaceHeld = false;
    std::array<Btn, 4> fixBtn;
    Meter inMeter, outMeter;
    std::array<ModuleButton, kNumModules> chain;
    std::array<KnobView, 4> knobs;
    int sel = 3;
    bool analyzing = false, analyzed = false, listening = false;
    float progress = 0; double t0 = 0; int openCount = 0;
    juce::String heard, action;
};

// ================================================================= Editor
VocalAIEditor::VocalAIEditor (VocalAIProcessor& p) : AudioProcessorEditor (p), impl (new Impl (*this, p))
{
    impl->talkBtn.onSpace = [this] { impl->spaceHeld = impl->talkBtn.spaceDown; impl->talkChanged(); };
    setSize (920, 620);
    impl->layout();
    impl->refresh();
}
VocalAIEditor::~VocalAIEditor() = default;
void VocalAIEditor::paint (Graphics& g) { impl->paintAll (g); }
void VocalAIEditor::resized() { if (impl != nullptr) impl->layout(); }
void VocalAIEditor::testSelectModule (int m) { impl->select (m); impl->refresh(); }
void VocalAIEditor::testShowAnalysis() { impl->analyzed = true; impl->analyzing = false; impl->refresh(); }
void VocalAIEditor::testSetListening (bool on) { impl->spaceHeld = on; impl->talkChanged(); impl->refresh(); }
