#include "PluginEditor.h"
#include <complex>

using namespace juce;
using namespace nv;
using namespace nv::ui;
using SliderAtt = AudioProcessorValueTreeState::SliderAttachment;
using ButtonAtt = AudioProcessorValueTreeState::ButtonAttachment;

#ifndef VOCALIZER_VERSION
 #define VOCALIZER_VERSION "0.0.0"
#endif
#ifndef VOCALIZER_UPDATE_REPO
 #define VOCALIZER_UPDATE_REPO "musicbysilentone/vocalizer"
#endif

namespace nv::ui
{
// ------------------------------------------------------------------------------------------------
// Update check (same as GUNMAN): once per DAW session, ask GitHub for the latest release.
// If it is newer, the editor shows an UPDATE button that downloads the zip for this OS.
// ------------------------------------------------------------------------------------------------
struct UpdateInfo { String version, pageUrl, assetUrl, assetName; };

static bool isNewerVersion (const String& remote, const String& local)
{
    StringArray a, b;
    a.addTokens (remote.trimCharactersAtStart ("vV"), ".", "");
    b.addTokens (local, ".", "");
    for (int i = 0; i < 3; ++i)
    {
        const int x = a[i].getIntValue(), y = b[i].getIntValue();
        if (x != y) return x > y;
    }
    return false;
}

static UpdateInfo& sessionUpdate() { static UpdateInfo info; return info; }   // shared by all instances
static std::atomic<int>& updateCheckState() { static std::atomic<int> st { 0 }; return st; } // 0 not yet, 1 running, 2 done

static void checkForUpdateOnce()
{
   #ifdef VOCALIZER_NO_UPDATE_CHECK
    // offline tests: no network; VOCALIZER_FAKE_UPDATE=<version> simulates a newer release
    if (auto fake = SystemStats::getEnvironmentVariable ("VOCALIZER_FAKE_UPDATE", {}); fake.isNotEmpty())
    {
        sessionUpdate() = { fake, "https://github.com/" VOCALIZER_UPDATE_REPO "/releases", {}, {} };
        updateCheckState() = 2;
    }
    return;
   #endif
    int expected = 0;
    if (! updateCheckState().compare_exchange_strong (expected, 1)) return;
    Thread::launch ([]
    {
        URL url ("https://api.github.com/repos/" VOCALIZER_UPDATE_REPO "/releases/latest");
        auto stream = url.createInputStream (URL::InputStreamOptions (URL::ParameterHandling::inAddress)
                                                 .withConnectionTimeoutMs (6000)
                                                 .withExtraHeaders ("Accept: application/vnd.github+json\r\nUser-Agent: VOCALIZER"));
        UpdateInfo info;
        if (stream != nullptr)
        {
            auto json = JSON::parse (stream->readEntireStreamAsString());
            const auto tag = json["tag_name"].toString();
            if (tag.isNotEmpty() && isNewerVersion (tag, VOCALIZER_VERSION))
            {
                info = { tag.trimCharactersAtStart ("vV"), json["html_url"].toString(), {}, {} };
               #if JUCE_MAC
                const String want ("macOS");
               #else
                const String want ("Windows");
               #endif
                if (auto* assets = json["assets"].getArray())
                    for (auto& asset : *assets)
                        if (asset["name"].toString().contains (want))
                        {
                            info.assetUrl = asset["browser_download_url"].toString();
                            info.assetName = asset["name"].toString();
                        }
            }
        }
        MessageManager::callAsync ([info] { sessionUpdate() = info; updateCheckState() = 2; });
    });
}

// ------------------------------------------------------------------------------------------------
// helpers
// ------------------------------------------------------------------------------------------------
static String u8 (const char* s) { return String::fromUTF8 (s); }

static void drawPanel (Graphics& g, Rectangle<float> r, Colour border = col::border, Colour fill = col::panel)
{
    g.setColour (fill);
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (border);
    g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
}

static float drawParagraph (Graphics& g, const String& text, Rectangle<float> area, const Font& font, Colour c,
                            Justification just = Justification::topLeft)
{
    AttributedString as;
    as.setText (text);
    as.setFont (font);
    as.setColour (c);
    as.setJustification (just);
    as.setWordWrap (AttributedString::byWord);
    as.setLineSpacing (3.0f);
    TextLayout tl;
    tl.createLayout (as, area.getWidth());
    tl.draw (g, area.withHeight (tl.getHeight()));
    return tl.getHeight();
}

static void setupRotary (Slider& s, const ParamDef* d)
{
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    if (d != nullptr) s.setDoubleClickReturnValue (true, d->def);
    s.setMouseDragSensitivity (220);
}

static String paramText (VocalizerProcessor& p, const char* pid)
{
    if (auto* prm = p.apvts.getParameter (pid))
        return prm->getCurrentValueAsText();
    return {};
}

// Level text in the unit the user picked (dBFS peak/RMS or LUFS)
static String levelText (float dbfs, float lufs, bool useLufs, int decimals = 1)
{
    const float v = useLufs ? lufs : dbfs;
    if (v <= -99.0f) return String ("-inf ") + (useLufs ? "LUFS" : "dBFS");
    return String (v, decimals) + (useLufs ? " LUFS" : " dBFS");
}

static String paramLabel (const ParamDef& d, Lang l) { return u8 (l == Lang::CZ ? d.cz : d.en); }

static void drawLogo (Graphics& g, Rectangle<float> r)
{
    g.setColour (Colour (0xff1a1426));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (col::accent);
    g.drawRoundedRectangle (r.reduced (0.75f), 7.0f, 1.5f);
    Path p;
    const float x = r.getX(), y = r.getY(), s = r.getWidth() / 26.0f;
    p.startNewSubPath (x + 6 * s, y + 13 * s);
    p.lineTo (x + 8 * s, y + 13 * s); p.lineTo (x + 10 * s, y + 8 * s); p.lineTo (x + 13 * s, y + 18 * s);
    p.lineTo (x + 16 * s, y + 10 * s); p.lineTo (x + 18 * s, y + 13 * s); p.lineTo (x + 20 * s, y + 13 * s);
    g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
}

// ------------------------------------------------------------------------------------------------
// Power (bypass) button
// ------------------------------------------------------------------------------------------------
class PowerButton : public Button
{
public:
    PowerButton() : Button ("Bypass") { setClickingTogglesState (true); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const bool bypassed = getToggleState();
        g.setColour (over ? col::panelHi : col::panel);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (bypassed ? col::amber : col::border);
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        auto c = r.getCentre();
        Path p;
        p.addCentredArc (c.x, c.y, 7, 7, 0, 0.75f, MathConstants<float>::twoPi - 0.75f, true);
        p.startNewSubPath (c.x, c.y - 9); p.lineTo (c.x, c.y - 2);
        g.setColour (bypassed ? col::amber : col::muted);
        g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }
};

// ------------------------------------------------------------------------------------------------
// Module tile: name, 1-2 main knobs, power switch
// ------------------------------------------------------------------------------------------------
class ModuleTile : public Component
{
public:
    ModuleTile (VocalizerProcessor& proc, int m, std::function<void (int)> onSelect)
        : p (proc), module (m), select (std::move (onSelect))
    {
        addAndMakeVisible (power);
        powerAtt = std::make_unique<ButtonAtt> (p.apvts, onParamId (m), power);
        for (auto* d : paramsOf (m))
            if (d->tile)
            {
                auto s = std::make_unique<Slider>();
                setupRotary (*s, d);
                s->onDragStart = [this] { select (module); };
                addAndMakeVisible (*s);
                atts.push_back (std::make_unique<SliderAtt> (p.apvts, d->id, *s));
                defs.push_back (d);
                knobs.push_back (std::move (s));
            }
    }

    void setSelected (bool s) { if (selected != s) { selected = s; repaint(); } }
    void setHelp (bool h) { if (help != h) { help = h; repaint(); } }
    void setLang (Lang l) { lang = l; updateTooltips(); repaint(); }

    void mouseDown (const MouseEvent&) override { select (module); }

    void paint (Graphics& g) override
    {
        const bool on = power.getToggleState();
        auto r = getLocalBounds().toFloat();
        drawPanel (g, r, selected ? col::accent : col::border, selected ? col::panelHi : col::panel);
        if (! on)
        {
            g.setColour (col::bg.withAlpha (0.45f));
            g.fillRoundedRectangle (r, 12.0f);
        }

        const auto& txt = moduleText (module, lang);
        g.setFont (sans (13.0f, true));
        g.setColour (col::text);
        auto nameR = Rectangle<float> (6, 10, r.getWidth() - 12, 18);
        const String name = u8 (txt.name);
        g.drawText (name, nameR, Justification::centred);
        if (p.isModuleEdited (module))
        {
            const float tw = GlyphArrangement::getStringWidth (sans (13.0f, true), name);
            g.setColour (col::amber);
            g.fillEllipse (nameR.getCentreX() + tw * 0.5f + 4, nameR.getCentreY() - 3, 6, 6);
        }

        // labels on one common baseline for every tile (one or two knobs)
        const float colW = knobs.size() > 1 ? r.getWidth() * 0.5f - 4 : r.getWidth() - 12;
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            auto kb = knobs[i]->getBounds().toFloat();
            auto colR = Rectangle<float> (kb.getCentreX() - colW * 0.5f, labelY, colW, 13);
            g.setFont (sans (10.5f));
            g.setColour (col::muted);
            g.drawText (paramLabel (*defs[i], lang), colR, Justification::centred);
            g.setFont (mono (10.5f));
            g.setColour (col::text);
            g.drawText (paramText (p, defs[i]->id), colR.translated (0, 13), Justification::centred);
        }

        if (help)
        {
            auto hr = Rectangle<float> (8, labelY + 30, r.getWidth() - 16, 32);
            drawParagraph (g, u8 (txt.shortText), hr, sans (11.0f), col::accentLt, Justification::centredTop);
        }
    }

    void resized() override
    {
        // every tile: name at the top, knobs centred on one line, labels on one baseline, switch at the bottom
        const int w = getWidth();
        constexpr int knobCentreY = 62;
        if (knobs.size() == 1)
            knobs[0]->setBounds (w / 2 - 26, knobCentreY - 26, 52, 52);
        else
            for (size_t i = 0; i < knobs.size(); ++i)
            {
                const int cx = (int) std::round (w * (i == 0 ? 0.28f : 0.72f));
                knobs[i]->setBounds (cx - 21, knobCentreY - 21, 42, 42);
            }
        labelY = (float) knobCentreY + 32;
        power.setBounds (w / 2 - 20, getHeight() - 30, 40, 22);
    }

private:
    void updateTooltips()
    {
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setTooltip (paramLabel (*defs[i], lang));
        power.setTooltip (u8 (moduleText (module, lang).name) + " on/off");
    }

    VocalizerProcessor& p;
    int module;
    std::function<void (int)> select;
    bool selected = false, help = false;
    Lang lang = Lang::EN;
    float labelY = 94;
    ToggleButton power;
    std::unique_ptr<ButtonAtt> powerAtt;
    std::vector<std::unique_ptr<Slider>> knobs;
    std::vector<std::unique_ptr<SliderAtt>> atts;
    std::vector<const ParamDef*> defs;
};

// ------------------------------------------------------------------------------------------------
// Segmented switch bound to a stepped parameter (Tube | Overdrive, Sidechain | Frequency)
// ------------------------------------------------------------------------------------------------
class ParamSegment : public Component
{
public:
    ParamSegment (VocalizerProcessor& proc, const char* paramId, std::initializer_list<const char*> labels)
        : p (proc), pid (paramId)
    {
        int i = 0;
        for (auto* l : labels)
        {
            auto b = std::make_unique<TextButton> (l);
            b->getProperties().set ("style", "ghost");
            b->getProperties().set ("fontSize", 12.0);
            b->onClick = [this, i] { set ((float) i); };
            addAndMakeVisible (*b);
            buttons.push_back (std::move (b));
            ++i;
        }
        sync();
    }
    void sync()
    {
        const int cur = roundToInt (p.apvts.getRawParameterValue (pid)->load());
        for (size_t i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState ((int) i == cur, dontSendNotification);
    }
    void paint (Graphics& g) override
    {
        g.setColour (col::bg); g.fillRoundedRectangle (getLocalBounds().toFloat(), 8);
        g.setColour (col::border); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8, 1);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (3);
        const int w = r.getWidth() / (int) buttons.size();
        for (auto& b : buttons) b->setBounds (r.removeFromLeft (w));
    }
private:
    void set (float v)
    {
        if (auto* prm = p.apvts.getParameter (pid))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            prm->endChangeGesture();
        }
        sync();
    }
    VocalizerProcessor& p;
    const char* pid;
    std::vector<std::unique_ptr<TextButton>> buttons;
};

// ------------------------------------------------------------------------------------------------
// Detail panel: picture of what the module does + its controls (Simple: up to 3 sliders, Advanced: all)
// ------------------------------------------------------------------------------------------------
class DetailPanel : public Component, private ComboBox::Listener
{
public:
    explicit DetailPanel (VocalizerProcessor& proc) : p (proc)
    {
        resetBtn.getProperties().set ("style", "ghost");
        resetBtn.getProperties().set ("fontSize", 12.0);
        resetBtn.setColour (TextButton::textColourOffId, col::accentLt);
        resetBtn.onClick = [this] { if (module >= 0) p.resetModuleToAuto (module); };
        addAndMakeVisible (resetBtn);
        sourceBox.addListener (this);
        addChildComponent (sourceBox);
    }

    void rebuild (int m, bool advanced, Lang l)
    {
        module = m; adv = advanced; lang = l;
        atts.clear(); sliders.clear(); shown.clear();
        bigAtt.reset(); bigKnob.reset(); segment.reset();
        resetBtn.setButtonText (tr ("resetAuto", lang));

        for (auto* d : paramsOf (m))
            if ((adv || d->simple) && d->unit != Unit::SatType && d->unit != Unit::FitMode)
                shown.push_back (d);

        for (auto* d : shown)
        {
            auto s = std::make_unique<Slider>();
            if (adv) setupRotary (*s, d);
            else
            {
                s->setSliderStyle (Slider::LinearHorizontal);
                s->setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
                s->setDoubleClickReturnValue (true, d->def);
            }
            addAndMakeVisible (*s);
            atts.push_back (std::make_unique<SliderAtt> (p.apvts, d->id, *s));
            sliders.push_back (std::move (s));
        }

        if (m == Sat)    segment = std::make_unique<ParamSegment> (p, "st_type", std::initializer_list<const char*> { "Tube", "Overdrive" });
        if (m == MixFit) segment = std::make_unique<ParamSegment> (p, "mf_mode", std::initializer_list<const char*> { "Sidechain", "Frequency" });
        if (segment) addAndMakeVisible (*segment);
        sourceBox.setVisible (m == MixFit);
        if (m == MixFit) refreshSources (true);

        if (m == DeEss || m == Comp || m == Sat || m == Delay || m == Stereo)
        {
            for (auto* d : paramsOf (m))
                if (d->tile)
                {
                    bigDef = d;
                    bigKnob = std::make_unique<Slider>();
                    setupRotary (*bigKnob, d);
                    bigKnob->setColour (Slider::backgroundColourId, col::panel);
                    addAndMakeVisible (*bigKnob);
                    bigAtt = std::make_unique<SliderAtt> (p.apvts, d->id, *bigKnob);
                    break;
                }
        }
        resized();
        repaint();
    }

    // called by the editor timer (~30 Hz)
    void tick()
    {
        if (module == EQ)
        {
            computeSpectrum (p.chain.tapPreEq, specPre);
            computeSpectrum (p.chain.tapPostEq, specPost);
        }
        if (segment && ++slowTick % 10 == 0) segment->sync();
        if (module == MixFit && slowTick % 15 == 0) refreshSources (false);
    }

    void paint (Graphics& g) override
    {
        drawPanel (g, getLocalBounds().toFloat());
        if (module < 0) return;
        const auto& txt = moduleText (module, lang);

        g.setFont (sans (20.0f, true));
        g.setColour (col::text);
        const String title = u8 (txt.name);
        g.drawText (title, pad, 16, 300, 30, Justification::centredLeft);
        const float tw = GlyphArrangement::getStringWidth (sans (20.0f, true), title);
        if (module != MixFit)
        {
            g.setFont (sans (13.0f));
            g.setColour (col::muted);
            g.drawText (u8 (txt.shortText), (int) (pad + tw + 12), 16, 300, 30, Justification::centredLeft);
        }
        if (module == EQ) drawEqLegend (g);
        if (module == MixFit)
        {
            g.setFont (sans (12.0f)); g.setColour (col::muted);
            g.drawText (tr ("source", lang), sourceBox.getX() - 56, 16, 50, 30, Justification::centredRight);
        }

        g.setColour (col::bg);
        g.fillRoundedRectangle (visual, 8.0f);
        nodes.clear();
        if (module == EQ) drawEq (g);
        else if (module == Reverb) drawReverbEq (g);
        else if (module == Input) drawInput (g);
        else if (module == MixFit) drawFit (g);
        else drawPlain (g);

        // labels + values of the controls
        for (size_t i = 0; i < sliders.size(); ++i)
        {
            auto sb = sliders[i]->getBounds().toFloat();
            if (adv)
            {
                auto lr = Rectangle<float> (sb.getCentreX() - 55, sb.getBottom() + 4, 110, 14);
                g.setFont (sans (11.0f)); g.setColour (col::muted);
                g.drawText (paramLabel (*shown[i], lang), lr, Justification::centred);
                g.setFont (mono (12.0f)); g.setColour (col::text);
                g.drawText (paramText (p, shown[i]->id), lr.translated (0, 15), Justification::centred);
            }
            else
            {
                g.setFont (sans (13.0f)); g.setColour (col::text);
                g.drawText (paramLabel (*shown[i], lang), Rectangle<float> ((float) pad, sb.getY(), labelW, sb.getHeight()), Justification::centredLeft);
                g.setFont (mono (13.0f));
                g.drawText (paramText (p, shown[i]->id), Rectangle<float> ((float) getWidth() - pad - valueW, sb.getY(), valueW, sb.getHeight()), Justification::centredRight);
            }
        }
    }

    void resized() override
    {
        const int w = getWidth();
        resetBtn.setBounds (w - pad - 120, 16, 120, 30);
        int headerRight = resetBtn.getX() - 10;
        if (segment)
        {
            const int sw = module == MixFit ? 190 : 170;
            segment->setBounds (headerRight - sw, 16, sw, 30);
            headerRight = segment->getX() - 10;
        }
        if (module == MixFit)
            sourceBox.setBounds (headerRight - 210, 16, 210, 30);

        visual = Rectangle<float> ((float) pad, 58, (float) w - 2 * pad, 210);
        if (bigKnob)
            bigKnob->setBounds ((int) visual.getCentreX() - 170, (int) visual.getCentreY() - 65, 130, 130);

        const int top = (int) visual.getBottom() + 18;
        if (adv)
        {
            const int count = (int) sliders.size();
            const int colW = std::min (120, (int) visual.getWidth() / std::max (1, count));
            const int startX = (int) visual.getCentreX() - colW * count / 2;
            for (int i = 0; i < count; ++i)
                sliders[(size_t) i]->setBounds (startX + i * colW + colW / 2 - 27, top, 54, 54);
        }
        else
            for (size_t i = 0; i < sliders.size(); ++i)
                sliders[i]->setBounds (pad + (int) labelW + 12, top + (int) i * 44, w - 2 * pad - (int) labelW - (int) valueW - 24, 34);
    }

    // ---------- dragging the points of the EQ / reverb EQ graphs ----------
    void mouseMove (const MouseEvent& e) override
    {
        setMouseCursor (hitNode (e.position) >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor);
    }

    void mouseDown (const MouseEvent& e) override
    {
        dragNode = hitNode (e.position);
        if (dragNode < 0) return;
        for (auto* id : { nodes[(size_t) dragNode].xParam, nodes[(size_t) dragNode].yParam })
            if (id != nullptr) if (auto* prm = p.apvts.getParameter (id)) prm->beginChangeGesture();
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (dragNode < 0 || dragNode >= (int) nodes.size()) return;
        const auto& nd = nodes[(size_t) dragNode];
        if (nd.xParam != nullptr)
            setRaw (nd.xParam, (float) freqAt (e.position.x));
        if (nd.yParam != nullptr)
        {
            float db = dbAt (e.position.y);
            if (nd.yScale > 0.01f) db /= nd.yScale;        // EQ Mix scales the gains
            setRaw (nd.yParam, db);
        }
        repaint();
    }

    void mouseUp (const MouseEvent&) override
    {
        if (dragNode >= 0 && dragNode < (int) nodes.size())
            for (auto* id : { nodes[(size_t) dragNode].xParam, nodes[(size_t) dragNode].yParam })
                if (id != nullptr) if (auto* prm = p.apvts.getParameter (id)) prm->endChangeGesture();
        dragNode = -1;
    }

    void mouseDoubleClick (const MouseEvent& e) override
    {
        const int n = hitNode (e.position);
        if (n < 0) return;
        for (auto* id : { nodes[(size_t) n].xParam, nodes[(size_t) n].yParam })
            if (id != nullptr)
                if (auto* d = findDef (id))
                    if (auto* prm = p.apvts.getParameter (id))
                    {
                        prm->beginChangeGesture();
                        prm->setValueNotifyingHost (prm->convertTo0to1 (d->def));
                        prm->endChangeGesture();
                    }
    }

private:
    struct Node { float x, y; const char* xParam; const char* yParam; float yScale; };

    int hitNode (Point<float> pos) const
    {
        int best = -1; float bestD = 15.0f;
        for (size_t i = 0; i < nodes.size(); ++i)
        {
            const float d = pos.getDistanceFrom ({ nodes[i].x, nodes[i].y });
            if (d < bestD) { bestD = d; best = (int) i; }
        }
        return best;
    }
    Rectangle<float> graphArea() const { return visual.reduced (0, 6); }
    double freqAt (float x) const { auto v = graphArea(); return 20.0 * std::pow (10.0, 3.0 * jlimit (0.0f, 1.0f, (x - v.getX()) / v.getWidth())); }
    float dbAt (float y) const { auto v = graphArea(); return (v.getCentreY() - y) / (v.getHeight() * 0.5f) * 15.0f; }
    float xOfF (double f) const { auto v = graphArea(); return v.getX() + (float) (std::log10 (f / 20.0) / 3.0) * v.getWidth(); }
    float yOfDb (double db) const { auto v = graphArea(); return v.getCentreY() - (float) (db / 15.0) * v.getHeight() * 0.5f; }

    void setRaw (const char* pid, float value)
    {
        if (auto* prm = p.apvts.getParameter (pid))
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));
    }
    float get (const char* pid) const { return p.apvts.getRawParameterValue (pid)->load(); }

    static double magOf (std::initializer_list<const dsp::Biquad*> filters, double f, double sr)
    {
        const double w = MathConstants<double>::twoPi * f / sr;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        double m = 1.0;
        for (auto* b : filters)
            m *= std::abs ((double) b->b0 + (double) b->b1 * z1 + (double) b->b2 * z2)
               / std::abs (1.0 + (double) b->a1 * z1 + (double) b->a2 * z2);
        return 20.0 * std::log10 (std::max (m, 1e-6));
    }

    void drawGrid (Graphics& g)
    {
        const auto v = graphArea();
        g.setColour (col::borderDim);
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
            g.drawVerticalLine ((int) xOfF (f), v.getY(), v.getBottom());
        g.setColour (col::border);
        g.drawHorizontalLine ((int) yOfDb (0), v.getX(), v.getRight());
    }

    void drawFreqLabels (Graphics& g)
    {
        const auto v = graphArea();
        g.setColour (col::muted); g.setFont (mono (10.0f));
        const double labelHz[] = { 100.0, 1000.0, 10000.0 };
        const char* labelTxt[] = { "100", "1k", "10k" };
        for (int i = 0; i < 3; ++i)
            g.drawText (labelTxt[i], Rectangle<float> (xOfF (labelHz[i]) - 20, v.getBottom() - 14, 40, 12), Justification::centred);
    }

    // curve + fill + draggable numbered points
    template <typename Mag>
    void drawCurveAndNodes (Graphics& g, Mag mag, bool on, const std::vector<std::tuple<double, const char*, const char*, float, String>>& pts)
    {
        const auto v = graphArea();
        Path curve, fill;
        bool first = true;
        for (float x = v.getX(); x <= v.getRight(); x += 2.0f)
        {
            const double f = 20.0 * std::pow (10.0, 3.0 * (x - v.getX()) / v.getWidth());
            const float y = jlimit (v.getY(), v.getBottom(), yOfDb (on ? mag (f) : 0.0));
            if (first) { curve.startNewSubPath (x, y); fill.startNewSubPath (x, yOfDb (0)); first = false; }
            else curve.lineTo (x, y);
            fill.lineTo (x, y);
        }
        fill.lineTo (v.getRight(), yOfDb (0));
        fill.closeSubPath();
        g.setColour (col::accent.withAlpha (0.12f));
        g.fillPath (fill);
        g.setColour (on ? col::accent : col::muted);
        g.strokePath (curve, PathStrokeType (2.5f));

        for (auto& [f, xp, yp, yScale, label] : pts)
        {
            const float x = xOfF (f), y = jlimit (v.getY() + 9, v.getBottom() - 9, yOfDb (on ? mag (f) : 0.0));
            const bool active = dragNode >= 0 && dragNode == (int) nodes.size();
            g.setColour (active ? col::accent : col::bg); g.fillEllipse (x - 10, y - 10, 20, 20);
            g.setColour (col::accent); g.drawEllipse (x - 10, y - 10, 20, 20, 2.0f);
            g.setColour (col::text); g.setFont (mono (10.0f));
            g.drawText (label, Rectangle<float> (x - 10, y - 10, 20, 20), Justification::centred);
            nodes.push_back ({ x, y, xp, yp, yScale });
        }
    }

    // --- EQ: live spectrum before/after + EQ curve with draggable points ---
    void drawEq (Graphics& g)
    {
        const double sr = 48000.0;
        const bool on = get ("eq_on") > 0.5f;
        const float mix = get ("eq_mix");
        dsp::Biquad h1, h2, mud, pres, air;
        h1.highpass (sr, get ("eq_lowcut"), 0.54); h2.highpass (sr, get ("eq_lowcut"), 1.31);
        mud.peak (sr, get ("eq_mud_freq"), 1.0, get ("eq_mud") * mix);
        pres.peak (sr, get ("eq_pres_freq"), 0.9, get ("eq_pres") * mix);
        air.highShelf (sr, 10000.0, get ("eq_air") * mix);
        auto mag = [&] (double f) { return magOf ({ &h1, &h2, &mud, &pres, &air }, f, sr); };
        const auto v = graphArea();

        drawGrid (g);

        auto specPath = [&] (const std::vector<float>& spec, bool closed)
        {
            Path path;
            const int pts = (int) spec.size();
            for (int k = 0; k < pts; ++k)
            {
                const float x = v.getX() + v.getWidth() * (float) k / (float) (pts - 1);
                const float y = jlimit (v.getY(), v.getBottom(), v.getY() + (specTop - spec[(size_t) k]) / (specTop - specBottom) * v.getHeight());
                if (k == 0) { if (closed) { path.startNewSubPath (x, v.getBottom()); path.lineTo (x, y); } else path.startNewSubPath (x, y); }
                else path.lineTo (x, y);
            }
            if (closed) { path.lineTo (v.getRight(), v.getBottom()); path.closeSubPath(); }
            return path;
        };
        if (specPre.size() > 1)
        {
            g.setColour (preColour.withAlpha (0.30f));
            g.fillPath (specPath (specPre, true));
            g.setColour (preColour.withAlpha (0.75f));
            g.strokePath (specPath (specPre, false), PathStrokeType (1.0f));
        }
        // what the EQ changed: area between "before" and "after" - orange = reduced, blue = boosted
        if (specPre.size() > 1 && specPost.size() == specPre.size() && on)
        {
            const int pts = (int) specPre.size();
            auto sy = [&] (float db) { return jlimit (v.getY(), v.getBottom(), v.getY() + (specTop - db) / (specTop - specBottom) * v.getHeight()); };
            for (int k = 0; k + 1 < pts; ++k)
            {
                const float d = 0.5f * ((specPost[(size_t) k] - specPre[(size_t) k]) + (specPost[(size_t) k + 1] - specPre[(size_t) k + 1]));
                if (std::abs (d) < 0.3f) continue;
                const float x0 = v.getX() + v.getWidth() * (float) k / (float) (pts - 1);
                const float x1 = v.getX() + v.getWidth() * (float) (k + 1) / (float) (pts - 1);
                Path q;
                q.startNewSubPath (x0, sy (specPre[(size_t) k]));
                q.lineTo (x1, sy (specPre[(size_t) k + 1]));
                q.lineTo (x1, sy (specPost[(size_t) k + 1]));
                q.lineTo (x0, sy (specPost[(size_t) k]));
                q.closeSubPath();
                g.setColour ((d < 0 ? cutColour : boostColour).withAlpha (jlimit (0.25f, 0.75f, 0.25f + std::abs (d) * 0.08f)));
                g.fillPath (q);
            }
        }
        if (specPost.size() > 1)
        {
            g.setColour (col::accentLt.withAlpha (0.9f));
            g.strokePath (specPath (specPost, false), PathStrokeType (1.6f));
        }

        drawCurveAndNodes (g, mag, on, {
            { (double) get ("eq_lowcut"), "eq_lowcut", nullptr, 0.0f, "1" },
            { (double) get ("eq_mud_freq"), "eq_mud_freq", "eq_mud", mix, "2" },
            { (double) get ("eq_pres_freq"), "eq_pres_freq", "eq_pres", mix, "3" },
            { 10000.0, nullptr, "eq_air", mix, "4" } });

        if (on)
        {
            double minDb = 0, maxDb = 0, minF = 0, maxF = 0;
            for (double f = 30.0; f <= 16000.0; f *= 1.02)
            {
                const double m = mag (f);
                if (f > std::max (40.0, (double) get ("eq_lowcut") * 1.6) && m < minDb) { minDb = m; minF = f; }
                if (m > maxDb) { maxDb = m; maxF = f; }
            }
            auto tag = [&] (double f, double db, Colour c)
            {
                const String t = (db > 0 ? "+" : String::fromUTF8 ("\xe2\x88\x92")) + String (std::abs (db), 1) + " dB @ "
                               + (f >= 1000.0 ? String (f / 1000.0, 1) + "k" : String (roundToInt (f))) + " Hz";
                g.setFont (mono (10.5f));
                const float tw = GlyphArrangement::getStringWidth (mono (10.5f), t) + 12;
                const float x = jlimit (v.getX() + 2, v.getRight() - tw - 2, xOfF (f) - tw * 0.5f);
                const float y = db < 0 ? v.getBottom() - 38 : v.getY() + 6;
                g.setColour (col::bg.withAlpha (0.85f)); g.fillRoundedRectangle (x, y, tw, 16, 4);
                g.setColour (c); g.drawRoundedRectangle (x, y, tw, 16, 4, 1.0f);
                g.drawText (t, Rectangle<float> (x, y, tw, 16), Justification::centred);
            };
            if (minDb < -0.5) tag (minF, minDb, cutColour);
            if (maxDb > 0.5)  tag (maxF, maxDb, boostColour);
        }
        drawFreqLabels (g);
    }

    // --- Reverb: the reverb's EQ with draggable points (low cut, mid, high cut) + size/mix knob info ---
    void drawReverbEq (Graphics& g)
    {
        const double sr = 48000.0;
        const bool on = get ("rv_on") > 0.5f;
        dsp::Biquad lc, hc, mid;
        lc.highpass (sr, get ("rv_lowcut"), 0.7071);
        hc.lowpass (sr, get ("rv_highcut"), 0.7071);
        mid.peak (sr, get ("rv_mid_freq"), 0.8, get ("rv_mid"));
        auto mag = [&] (double f) { return magOf ({ &lc, &hc, &mid }, f, sr); };
        drawGrid (g);
        drawCurveAndNodes (g, mag, on, {
            { (double) get ("rv_lowcut"), "rv_lowcut", nullptr, 0.0f, "L" },
            { (double) get ("rv_mid_freq"), "rv_mid_freq", "rv_mid", 1.0f, "M" },
            { (double) get ("rv_highcut"), "rv_highcut", nullptr, 0.0f, "H" } });
        g.setFont (sans (11.5f)); g.setColour (col::muted);
        g.drawText (tr ("reverbEq", lang), graphArea().reduced (10, 6).withHeight (16), Justification::topLeft);
        drawFreqLabels (g);
    }

    void computeSpectrum (const dsp::AudioTap& tap, std::vector<float>& out)
    {
        tap.readLatest (fftBuf.data(), fftSize);
        std::fill (fftBuf.begin() + fftSize, fftBuf.end(), 0.0f);
        window.multiplyWithWindowingTable (fftBuf.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftBuf.data(), true);

        const double sr = p.getSampleRate() > 0 ? p.getSampleRate() : 48000.0;
        const double binHz = sr / fftSize;
        const int half = fftSize / 2;
        const float norm = 10.0f * std::log10 (16.0f / ((float) fftSize * (float) fftSize)); // Hann, single-sided
        const int pts = 240;
        if ((int) out.size() != pts) out.assign ((size_t) pts, specBottom);

        for (int k = 0; k < pts; ++k)
        {
            const double f = 20.0 * std::pow (10.0, 3.0 * k / (pts - 1));
            const double b0 = (f / 1.0595) / binHz, b1 = (f * 1.0595) / binHz; // 1/6 octave
            double power = 0;
            if (b1 - b0 < 1.0)
            {
                const double b = jlimit (0.0, (double) half - 2, f / binHz);
                const int i = (int) b; const float fr = (float) (b - i);
                const float m = fftBuf[(size_t) i] + fr * (fftBuf[(size_t) i + 1] - fftBuf[(size_t) i]);
                power = (double) m * m;
            }
            else
            {
                int cnt = 0;
                for (int i = std::max (1, (int) std::ceil (b0)); i <= std::min (half - 1, (int) std::floor (b1)); ++i, ++cnt)
                    power += (double) fftBuf[(size_t) i] * fftBuf[(size_t) i];
                power /= std::max (1, cnt);
            }
            float db = 10.0f * (float) std::log10 (power + 1e-20) + norm + 3.0f * (float) std::log2 (f / 1000.0);
            db = jlimit (specBottom - 10.0f, specTop + 10.0f, db);
            float& o = out[(size_t) k];
            o += (db > o ? 0.5f : 0.12f) * (db - o);   // fast rise, slow fall
        }
    }

    void drawEqLegend (Graphics& g)
    {
        const float right = (float) resetBtn.getX() - 16;
        struct Item { String text; Colour c; int kind; };
        const Item items[] = {
            { tr ("specPre", lang), preColour.withAlpha (0.6f), 0 },
            { tr ("specPost", lang), col::accentLt, 1 },
            { tr ("eqCurve", lang), col::accent, 2 },
            { tr ("changeCut", lang), cutColour, 0 },
            { tr ("changeBoost", lang), boostColour, 0 },
        };
        float x = right;
        g.setFont (sans (11.5f));
        for (int i = 4; i >= 0; --i)
        {
            const float tw = GlyphArrangement::getStringWidth (sans (11.5f), items[i].text);
            x -= tw;
            g.setColour (col::muted);
            g.drawText (items[i].text, Rectangle<float> (x, 24, tw + 2, 14), Justification::centredLeft);
            x -= 20;
            g.setColour (items[i].c);
            if (items[i].kind == 0) g.fillRect (x, 27.0f, 14.0f, 8.0f);
            else g.fillRect (x, 30.0f, 14.0f, items[i].kind == 2 ? 2.5f : 1.6f);
            x -= 16;
        }
    }

    // --- Input: level in, gain applied, gate state ---
    void drawInput (Graphics& g)
    {
        inSmooth = std::max (p.inPeak.load(), inSmooth * 0.9f);
        gateSmooth += 0.25f * (p.chain.gateOpen.load() - gateSmooth);
        const float inDb = dsp::gainToDb (inSmooth);
        const bool lufs = p.unitsLufs();
        const float inLufs = p.inLoud.momentary.load();
        const float shownLevel = lufs ? inLufs : inDb;
        struct Row { String label; float frac; String value; Colour c; };
        const Row rows[] = {
            { tr ("inLevel", lang), jlimit (0.0f, 1.0f, (shownLevel + 60.0f) / 60.0f), levelText (inDb, inLufs, lufs), Colour (0xff3a3050) },
            { tr ("before", lang), jlimit (0.0f, 1.0f, (get ("in_gain") + 24.0f) / 48.0f), paramText (p, "in_gain"), col::accent },
            { tr ("gateState", lang), gateSmooth, gateSmooth > 0.5f ? tr ("open", lang) : tr ("closed", lang), col::accentLt },
        };
        float y = visual.getY() + 50;
        for (auto& r : rows)
        {
            g.setFont (sans (13.0f)); g.setColour (col::muted);
            g.drawText (r.label, Rectangle<float> (visual.getX() + 24, y - 10, 170, 20), Justification::centredLeft);
            auto bar = Rectangle<float> (visual.getX() + 200, y - 5, visual.getWidth() - 360, 10);
            g.setColour (col::borderDim); g.fillRoundedRectangle (bar, 5);
            g.setColour (r.c); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * r.frac), 5);
            g.setFont (mono (13.0f)); g.setColour (col::text);
            g.drawText (r.value, Rectangle<float> (bar.getRight() + 10, y - 10, 130, 20), Justification::centredRight);
            y += 55;
        }
    }

    // --- Other modules: one big main knob (+ gain reduction for dynamics) ---
    void drawPlain (Graphics& g)
    {
        if (! bigKnob) return;
        auto kb = bigKnob->getBounds().toFloat();
        const float x = kb.getRight() + 32;
        g.setFont (sans (22.0f, true)); g.setColour (col::text);
        g.drawText (paramLabel (*bigDef, lang), Rectangle<float> (x, kb.getY() + 22, 300, 28), Justification::centredLeft);
        g.setFont (mono (16.0f)); g.setColour (col::accentLt);
        g.drawText (paramText (p, bigDef->id), Rectangle<float> (x, kb.getY() + 52, 300, 22), Justification::centredLeft);
        g.setFont (sans (13.0f)); g.setColour (col::muted);
        g.drawText (tr ("mainControl", lang), Rectangle<float> (x, kb.getY() + 80, 360, 20), Justification::centredLeft);

        if (module == Comp || module == DeEss)
        {
            const float gr = module == Comp ? p.chain.compGr.load() : p.chain.deessGr.load();
            grSmooth = std::max (gr, grSmooth * 0.92f);
            auto bar = Rectangle<float> (x, kb.getY() + 108, 220, 6);
            g.setColour (col::borderDim); g.fillRoundedRectangle (bar, 3);
            g.setColour (col::amber); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * jlimit (0.0f, 1.0f, grSmooth / 12.0f)), 3);
            g.setFont (mono (11.0f)); g.setColour (col::muted);
            g.drawText ("GR " + (grSmooth > 0.05f ? String (-grSmooth, 1) : String ("0.0")) + " dB", Rectangle<float> (bar.getRight() + 10, bar.getY() - 6, 100, 18), Justification::centredLeft);
        }
    }

    // --- Mix fit: per band - vocal activity and how much the linked beat is turned down ---
    void drawFit (Graphics& g)
    {
        const auto v = visual.reduced (20, 16);
        const int slot = p.getLinkTargetSlot();
        const bool linked = slot >= 0;
        auto* sl = linked ? &link::Registry::get().slot (slot) : nullptr;
        const bool beatAlive = sl != nullptr && juce::Time::getMillisecondCounterHiRes() - sl->linkStamp.load() < 500.0;

        if (! linked)
        {
            g.setFont (sans (15.0f, true)); g.setColour (col::text);
            g.drawText (tr ("noLink", lang), v.withHeight (24), Justification::centredLeft);
            drawParagraph (g, tr ("fitHowTo", lang), v.withTrimmedTop (32).withWidth (std::min (v.getWidth(), 560.0f)), sans (13.0f), col::muted);
            drawParagraph (g, tr ("linkInProcess", lang), v.withTrimmedTop (90).withWidth (std::min (v.getWidth(), 560.0f)), sans (12.0f), col::muted);
            return;
        }

        // focus range
        const float lo = get ("mf_lo"), hi = get ("mf_hi");
        const bool freqMode = get ("mf_mode") > 0.5f;
        const float bandW = v.getWidth() / (float) link::numBands;
        const float barTop = v.getY() + 26, barH = v.getHeight() - 54;
        const float maxRed = 12.0f;

        g.setFont (sans (12.0f)); g.setColour (beatAlive ? col::green : col::muted);
        g.drawText ((beatAlive ? tr ("fitReceiving", lang) + ": " : tr ("fitNoSignal", lang) + ": ") + p.getLinkTargetName(),
                    v.withHeight (18), Justification::centredLeft);

        for (int b = 0; b < link::numBands; ++b)
        {
            const float f = link::bandCentres[b];
            const bool inFocus = f >= lo / 1.2f && f <= hi * 1.2f;
            auto col = Rectangle<float> (v.getX() + b * bandW + 8, barTop, bandW - 16, barH);
            g.setColour (inFocus ? col::panel : col::bg.brighter (0.02f));
            g.fillRoundedRectangle (col, 4);

            // vocal activity (bottom-up, purple)
            const float vdb = p.chain.fitBandDb[(size_t) b].load();
            const float act = jlimit (0.0f, 1.0f, (vdb + 70.0f) / 60.0f);
            g.setColour (col::accent.withAlpha (0.55f));
            g.fillRoundedRectangle (col.withTrimmedTop (col.getHeight() * (1.0f - act)).withTrimmedLeft (col.getWidth() * 0.55f), 3);

            // reduction of the beat (top-down, orange)
            const float red = freqMode ? (beatAlive ? sl->reductionDb[(size_t) b].load() : 0.0f)
                                       : (beatAlive ? sl->broadbandDb.load() : 0.0f);
            redSmooth[b] += 0.3f * (red - redSmooth[b]);
            g.setColour (cutColour.withAlpha (0.8f));
            g.fillRoundedRectangle (col.withHeight (col.getHeight() * jlimit (0.0f, 1.0f, redSmooth[b] / maxRed)).withTrimmedRight (col.getWidth() * 0.5f), 3);

            g.setFont (mono (10.0f)); g.setColour (col::muted);
            g.drawText (f >= 1000.f ? String (f / 1000.f, 1) + "k" : String (roundToInt (f)), Rectangle<float> (col.getX(), col.getBottom() + 4, col.getWidth(), 12), Justification::centred);
            if (redSmooth[b] > 0.3f)
            {
                g.setColour (col::text);
                g.drawText (String::fromUTF8 ("\xe2\x88\x92") + String (redSmooth[b], 1), Rectangle<float> (col.getX(), col.getY() + 4, col.getWidth(), 12), Justification::centred);
            }
        }
        // legend
        g.setFont (sans (11.5f));
        const float ly = v.getY();
        float lx = v.getRight() - 250;
        g.setColour (cutColour); g.fillRect (lx, ly + 5, 12.0f, 8.0f);
        g.setColour (col::muted); g.drawText (tr ("beatDucked", lang), Rectangle<float> (lx + 18, ly, 130, 18), Justification::centredLeft);
        lx += 150;
        g.setColour (col::accent.withAlpha (0.7f)); g.fillRect (lx, ly + 5, 12.0f, 8.0f);
        g.setColour (col::muted); g.drawText (tr ("vocalBands", lang), Rectangle<float> (lx + 18, ly, 80, 18), Justification::centredLeft);
    }

    // ---------- Mix fit source list ----------
    void refreshSources (bool force)
    {
        auto links = p.availableLinks();
        p.refreshLinkTarget();
        String sig;
        for (auto& l : links) sig << l.id << ":" << l.name << ";";
        sig << "|" << p.getLinkTargetId() << (int) lang;
        if (! force && sig == sourcesSig) return;
        sourcesSig = sig;
        sourceBox.clear (dontSendNotification);
        sourceBox.addItem (u8 ("\xe2\x80\x94 ") + tr ("noLink", lang), 1);
        int selectedItem = 1;
        for (auto& l : links)
        {
            sourceBox.addItem (l.name, l.id + 1);
            if (l.id == p.getLinkTargetId()) selectedItem = l.id + 1;
        }
        sourceBox.setSelectedId (selectedItem, dontSendNotification);
    }

    void comboBoxChanged (ComboBox*) override
    {
        const int id = sourceBox.getSelectedId();
        p.selectLinkTarget (id <= 1 ? 0 : id - 1);
        sourcesSig = {};
        repaint();
    }

    VocalizerProcessor& p;
    int module = -1, slowTick = 0, dragNode = -1;
    bool adv = false;
    Lang lang = Lang::EN;
    static constexpr int pad = 18;
    static constexpr float labelW = 140.0f, valueW = 100.0f;
    Rectangle<float> visual;
    TextButton resetBtn;
    ComboBox sourceBox;
    String sourcesSig;
    std::unique_ptr<ParamSegment> segment;
    std::vector<const ParamDef*> shown;
    std::vector<std::unique_ptr<Slider>> sliders;
    std::vector<std::unique_ptr<SliderAtt>> atts;
    std::unique_ptr<Slider> bigKnob;
    std::unique_ptr<SliderAtt> bigAtt;
    const ParamDef* bigDef = nullptr;
    std::vector<Node> nodes;
    float inSmooth = 0, gateSmooth = 1, grSmooth = 0, redSmooth[link::numBands] {};

    // spectrum analyser
    static constexpr int fftOrder = 12, fftSize = 1 << fftOrder;
    static constexpr float specTop = -10.0f, specBottom = -100.0f;
    const Colour cutColour { 0xfffb923c }, boostColour { 0xff60a5fa }, preColour { 0xff9a97a8 };
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann, false };
    std::vector<float> fftBuf = std::vector<float> ((size_t) fftSize * 2, 0.0f);
    std::vector<float> specPre, specPost;
};

// ------------------------------------------------------------------------------------------------
// Side panel: Auto mix (amount, character, re-analyze) or Help
// ------------------------------------------------------------------------------------------------
class SidePanel : public Component
{
public:
    std::function<void()> onReanalyze, onCloseHelp;

    explicit SidePanel (VocalizerProcessor& proc) : p (proc)
    {
        setupRotary (amount, nullptr);
        amount.setDoubleClickReturnValue (true, 0.8);
        amountAtt = std::make_unique<SliderAtt> (p.apvts, id::autoAmount, amount);
        addAndMakeVisible (amount);

        for (int i = 0; i < numCharacters; ++i)
        {
            auto& b = chars[(size_t) i];
            b.getProperties().set ("style", "soft");
            b.setColour (TextButton::buttonColourId, col::bg);
            b.onClick = [this, i]
            {
                if (auto* prm = p.apvts.getParameter (id::character))
                {
                    prm->beginChangeGesture();
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                    prm->endChangeGesture();
                }
            };
            addAndMakeVisible (b);
        }
        reanalyze.getProperties().set ("style", "outline");
        reanalyze.getProperties().set ("bold", true);
        reanalyze.onClick = [this] { if (onReanalyze) onReanalyze(); };
        addAndMakeVisible (reanalyze);

        output.setSliderStyle (Slider::LinearHorizontal);
        output.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        output.setDoubleClickReturnValue (true, 0.0);
        outputAtt = std::make_unique<SliderAtt> (p.apvts, id::outGain, output);
        addAndMakeVisible (output);

        for (int i = 0; i < numStyles; ++i) style.addItem (styleNames[i], i + 1);
        styleAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id::style, style);
        addAndMakeVisible (style);

        closeHelp.setButtonText ("x");
        closeHelp.onClick = [this] { if (onCloseHelp) onCloseHelp(); };
        addChildComponent (closeHelp);
    }

    void setState (bool helpOn, int m, Lang l)
    {
        help = helpOn; module = m; lang = l;
        for (int i = 0; i < numCharacters; ++i)
            chars[(size_t) i].setButtonText (tr (("char" + String (i)).toRawUTF8(), lang));
        reanalyze.setButtonText (tr ("reanalyze", lang));
        amount.setVisible (! help);
        for (auto& b : chars) b.setVisible (! help);
        reanalyze.setVisible (! help);
        output.setVisible (! help);
        style.setVisible (! help);
        style.setTooltip (tr ("styleTip", lang));
        closeHelp.setVisible (help);
        repaint();
    }

    void syncCharacter()
    {
        const int c = roundToInt (p.apvts.getRawParameterValue (id::character)->load());
        for (int i = 0; i < numCharacters; ++i)
            chars[(size_t) i].setToggleState (i == c, dontSendNotification);
    }

    void paint (Graphics& g) override
    {
        drawPanel (g, getLocalBounds().toFloat(), help ? col::accent : col::border);
        const float w = (float) getWidth();
        if (help)
        {
            const auto& t = moduleText (module, lang);
            g.setFont (sans (13.0f, true)); g.setColour (col::accentLt);
            g.drawText (tr ("help", lang) + u8 (" \xc2\xb7 ") + u8 (t.name), 18, 18, (int) w - 70, 24, Justification::centredLeft);
            float y = 58;
            g.setFont (sans (12.5f, true)); g.setColour (col::text);
            g.drawText (tr ("whatItDoes", lang), 18, (int) y, (int) w - 36, 18, Justification::centredLeft);
            y += 22;
            y += drawParagraph (g, u8 (t.what), { 18, y, w - 36, 200 }, sans (13.0f), col::helpText) + 18;
            g.setFont (sans (12.5f, true)); g.setColour (col::text);
            g.drawText (tr ("whenToTouch", lang), 18, (int) y, (int) w - 36, 18, Justification::centredLeft);
            y += 22;
            drawParagraph (g, u8 (t.tip), { 18, y, w - 36, 200 }, sans (13.0f), col::helpText);
            drawParagraph (g, tr ("clickModule", lang), { 18, (float) getHeight() - 40, w - 36, 30 }, sans (12.0f), col::muted);
            return;
        }
        g.setFont (mono (11.0f)); g.setColour (col::muted);
        g.drawText (tr ("autoMix", lang), pad, 16, 200, 20, Justification::centredLeft);
        const float tx = (float) amount.getRight() + 16;
        g.setFont (sans (14.0f, true)); g.setColour (col::text);
        g.drawText (tr ("autoAmount", lang), (int) tx, 50, (int) (w - tx - pad), 20, Justification::centredLeft);
        drawParagraph (g, tr ("autoAmountDesc", lang), { tx, 72, w - tx - pad, 50 }, sans (12.0f), col::muted);
        g.setFont (mono (12.0f)); g.setColour (col::text);
        g.drawText (String (roundToInt (p.apvts.getRawParameterValue (id::autoAmount)->load() * 100)) + " %",
                    amount.getX(), amount.getBottom() + 2, amount.getWidth(), 16, Justification::centred);
        g.setFont (sans (12.0f)); g.setColour (col::muted);
        g.drawText (tr ("style", lang), pad, style.getY() - 20, 200, 18, Justification::centredLeft);
        g.drawText (tr ("character", lang), pad, chars[0].getY() - 20, 200, 18, Justification::centredLeft);
        g.drawText (tr ("output", lang), pad, output.getY() - 20, 200, 18, Justification::centredLeft);
        g.setFont (mono (12.0f)); g.setColour (col::text);
        g.drawText (paramText (p, id::outGain), (int) w - pad - 90, output.getY() - 20, 90, 18, Justification::centredRight);

        // analysis summary
        const auto& a = p.getAnalysis();
        g.setFont (mono (11.0f));
        g.setColour (a.valid ? col::accentLt : col::muted);
        const String summary = a.valid ? (levelText (a.levelDb, a.levelLufs, p.unitsLufs()) + u8 ("  \xc2\xb7  S ") + String (a.sibFreq / 1000.0f, 1) + " kHz")
                                       : tr ("notAnalyzed", lang);
        g.drawText (summary, pad, reanalyze.getY() - 26, (int) w - 2 * pad, 18, Justification::centred);
    }

    void resized() override
    {
        const int w = getWidth(), inner = w - 2 * pad;
        amount.setBounds (pad, 42, 80, 80);
        style.setBounds (pad, 164, inner, 30);
        const int bw = (inner - 6) / 2;
        for (int i = 0; i < numCharacters; ++i)
            chars[(size_t) i].setBounds (pad + (i % 2) * (bw + 6), 226 + (i / 2) * 38, bw, 32);
        output.setBounds (pad, 324, inner, 26);
        reanalyze.setBounds (pad, getHeight() - pad - 40, inner, 40);
        closeHelp.setBounds (w - pad - 28, 16, 28, 28);
    }

private:
    VocalizerProcessor& p;
    bool help = false;
    int module = 1;
    Lang lang = Lang::EN;
    static constexpr int pad = 18;
    Slider amount, output;
    std::unique_ptr<SliderAtt> amountAtt, outputAtt;
    ComboBox style;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> styleAtt;
    std::array<TextButton, numCharacters> chars;
    TextButton reanalyze, closeHelp;
};

// ------------------------------------------------------------------------------------------------
// Analysis page: "play 30 s of solo vocals"
// ------------------------------------------------------------------------------------------------
class AnalysisPage : public Component
{
public:
    std::function<void()> onLeave, onUseAsLink;

    explicit AnalysisPage (VocalizerProcessor& proc) : p (proc)
    {
        primary.setColour (TextButton::buttonColourId, col::accent);
        primary.getProperties().set ("bold", true);
        primary.getProperties().set ("fontSize", 14.0);
        primary.onClick = [this]
        {
            if (p.getCaptureState() == VocalizerProcessor::CaptureState::Capturing) p.stopAndAnalyse();
            else p.startCapture();
        };
        restart.getProperties().set ("fontSize", 14.0);
        restart.onClick = [this] { p.startCapture(); };
        skip.getProperties().set ("style", "ghost");
        skip.getProperties().set ("fontSize", 14.0);
        skip.setColour (TextButton::textColourOffId, col::accentLt);
        skip.onClick = [this] { if (onLeave) onLeave(); };
        linkBtn.getProperties().set ("style", "outline");
        linkBtn.onClick = [this] { if (onUseAsLink) onUseAsLink(); };
        for (auto* b : { &primary, &restart, &skip, &linkBtn }) addAndMakeVisible (b);
    }

    void setLang (Lang l) { lang = l; updateTexts(); repaint(); }

    void tick()
    {
        updateTexts();
        p.getWaveform (wave, 96);
        repaint();
    }

    void paint (Graphics& g) override
    {
        g.fillAll (col::bg);
        const auto st = p.getCaptureState();
        const double secs = p.getCapturedSeconds();
        const auto& a = p.getAnalysis();

        drawPanel (g, left);
        float x = left.getX() + 32, y = left.getY() + 32, w = left.getWidth() - 64;
        g.setFont (mono (11.0f)); g.setColour (col::accentLt);
        g.drawText (tr (st == VocalizerProcessor::CaptureState::Analysing ? "step2" : "step1", lang), (int) x, (int) y, (int) w, 14, Justification::centredLeft);
        y += 24;
        g.setFont (sans (36.0f, true)); g.setColour (col::text);
        g.drawText (tr ("analyzeTitle", lang), (int) x, (int) y, (int) w, 44, Justification::centredLeft);
        y += 54;
        y += drawParagraph (g, tr ("analyzeBody", lang), { x, y, std::min (w, 620.0f), 60 }, sans (15.0f), col::muted) + 20;

        // waveform box
        auto box = Rectangle<float> (x, y, w, left.getBottom() - y - 112);
        g.setColour (col::bg); g.fillRoundedRectangle (box, 10);
        g.setColour (col::borderDim); g.drawRoundedRectangle (box, 10, 1);
        auto inner = box.reduced (16, 14);
        // status line
        const bool hearing = p.inPeak.load() > 1.0e-4f;
        String status = st == VocalizerProcessor::CaptureState::Analysing ? tr ("analyzing", lang)
                      : st == VocalizerProcessor::CaptureState::Capturing ? (hearing ? tr ("listening", lang) : tr ("waiting", lang))
                      : String();
        const bool blink = (Time::getMillisecondCounter() / 500) % 2 == 0;
        g.setColour (col::accent.withAlpha (st == VocalizerProcessor::CaptureState::Capturing && hearing && ! blink ? 0.35f : 1.0f));
        g.fillEllipse (inner.getX(), inner.getY() + 3, 10, 10);
        g.setFont (sans (13.0f, true)); g.setColour (col::text);
        g.drawText (status, inner.withTrimmedLeft (20).withHeight (16), Justification::centredLeft);
        auto two = [] (int v) { return String (v).paddedLeft ('0', 2); };
        g.setFont (mono (13.0f));
        g.drawText ("00:" + two ((int) secs) + " / 00:30", inner.withHeight (16), Justification::centredRight);

        auto waveR = inner.withTrimmedTop (26).withTrimmedBottom (16);
        const float bw = waveR.getWidth() / (float) std::max<size_t> (1, wave.size());
        const float filledFrac = (float) (secs / VocalizerProcessor::captureSeconds);
        for (size_t i = 0; i < wave.size(); ++i)
        {
            const bool done = (float) i / (float) wave.size() < filledFrac;
            const float h = done ? jlimit (3.0f, waveR.getHeight(), std::pow (wave[i], 0.6f) * waveR.getHeight()) : 3.0f;
            g.setColour (done ? col::accent : col::border);
            g.fillRoundedRectangle (waveR.getX() + i * bw + 1, waveR.getCentreY() - h * 0.5f, std::max (1.0f, bw - 3), h, 1.5f);
        }
        auto prog = Rectangle<float> (inner.getX(), inner.getBottom() - 4, inner.getWidth(), 4);
        g.setColour (col::borderDim); g.fillRoundedRectangle (prog, 2);
        g.setColour (col::accent); g.fillRoundedRectangle (prog.withWidth (prog.getWidth() * jlimit (0.0f, 1.0f, filledFrac)), 2);

        g.setFont (sans (12.0f)); g.setColour (col::muted);
        g.drawText (tr ("tip", lang), (int) x, (int) left.getBottom() - 40, (int) w, 18, Justification::centredLeft);

        // right: detected values
        drawPanel (g, detected);
        float ry = detected.getY() + 20;
        g.setFont (mono (11.0f)); g.setColour (col::muted);
        g.drawText (tr ("detected", lang), (int) detected.getX() + 20, (int) ry, 200, 14, Justification::centredLeft);
        ry += 26;
        auto dash = u8 ("\xe2\x80\x94");
        const std::pair<const char*, String> rows[] = {
            { "level", a.valid ? levelText (a.levelDb, a.levelLufs, p.unitsLufs()) : dash },
            { "noise", a.valid ? levelText (a.noiseDb, a.noiseLufs, p.unitsLufs()) : dash },
            { "dynRange", a.valid ? String (a.dynRangeDb, 1) + " dB" : dash },
            { "mud", a.valid ? String (roundToInt (a.mudFreq)) + " Hz" : dash },
            { "sibilance", a.valid ? String (a.sibFreq / 1000.0f, 1) + " kHz" : dash },
            { "lowEnd", a.valid ? String (roundToInt (a.lowFreq)) + " Hz" : dash },
        };
        for (auto& [k, v] : rows)
        {
            auto rr = Rectangle<float> (detected.getX() + 20, ry, detected.getWidth() - 40, 30);
            g.setFont (sans (13.0f)); g.setColour (col::muted);
            g.drawText (tr (k, lang), rr, Justification::centredLeft);
            g.setFont (mono (13.0f)); g.setColour (col::text);
            g.drawText (v, rr, Justification::centredRight);
            g.setColour (Colour (0xff1e1829));
            g.drawHorizontalLine ((int) rr.getBottom(), rr.getX(), rr.getRight());
            ry += 32;
        }

        drawPanel (g, how);
        float hy = how.getY() + 20;
        g.setFont (mono (11.0f)); g.setColour (col::muted);
        g.drawText (tr ("howItWorks", lang), (int) how.getX() + 20, (int) hy, 200, 14, Justification::centredLeft);
        hy += 30;
        const int activeStep = st == VocalizerProcessor::CaptureState::Analysing ? 1 : 0;
        for (int i = 0; i < 3; ++i)
        {
            const bool act = i == activeStep;
            auto c = Rectangle<float> (how.getX() + 20, hy, 26, 26);
            g.setColour (act ? col::accent : col::border);
            if (act) g.fillEllipse (c); else g.drawEllipse (c.reduced (0.5f), 1.0f);
            g.setColour (act ? Colours::white : col::muted); g.setFont (mono (12.0f));
            g.drawText (String (i + 1), c, Justification::centred);
            g.setFont (sans (14.0f)); g.setColour (act ? col::text : col::muted);
            g.drawText (tr (("how" + String (i + 1)).toRawUTF8(), lang), Rectangle<float> (c.getRight() + 12, hy, how.getWidth() - 80, 26), Justification::centredLeft);
            hy += 40;
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().toFloat().reduced (24);
        left = r.withTrimmedRight (360);
        auto right = r.removeFromRight (340);
        detected = right.removeFromTop (260);
        how = right.withTrimmedTop (16);
        const int by = (int) left.getBottom() - 92;
        primary.setBounds ((int) left.getX() + 32, by, 220, 44);
        restart.setBounds (primary.getRight() + 12, by, 120, 44);
        skip.setBounds ((int) left.getRight() - 32 - 300, by, 300, 44);
        linkBtn.setBounds ((int) how.getX() + 20, (int) how.getBottom() - 20 - 40, (int) how.getWidth() - 40, 40);
    }

private:
    void updateTexts()
    {
        const auto st = p.getCaptureState();
        primary.setButtonText (st == VocalizerProcessor::CaptureState::Capturing ? tr ("stopAnalyze", lang) : tr ("restart", lang));
        primary.setEnabled (st != VocalizerProcessor::CaptureState::Analysing
                            && (st != VocalizerProcessor::CaptureState::Capturing || p.getCapturedSeconds() >= 3.0));
        restart.setButtonText (tr ("restart", lang));
        restart.setVisible (st == VocalizerProcessor::CaptureState::Capturing);
        skip.setButtonText (p.getAnalysis().valid ? tr ("back", lang) : tr ("skip", lang));
        skip.setEnabled (st != VocalizerProcessor::CaptureState::Analysing);
        linkBtn.setButtonText (tr ("useAsLink", lang));
    }

    VocalizerProcessor& p;
    Lang lang = Lang::EN;
    TextButton primary, restart, skip, linkBtn;
    Rectangle<float> left, detected, how;
    std::vector<float> wave;
};

// ------------------------------------------------------------------------------------------------
// Link view: this instance sits on the beat track and makes room for a vocal (Mix fit)
// ------------------------------------------------------------------------------------------------
class LinkView : public Component
{
public:
    std::function<void()> onBackToVocal;

    explicit LinkView (VocalizerProcessor& proc) : p (proc)
    {
        name.setText (p.getLinkName(), dontSendNotification);
        name.setFont (sans (15.0f));
        name.setJustification (Justification::centredLeft);
        name.setIndents (10, 0);
        name.onReturnKey = [this] { p.setLinkName (name.getText()); name.setText (p.getLinkName(), dontSendNotification); };
        name.onFocusLost = name.onReturnKey;
        addAndMakeVisible (name);
        back.getProperties().set ("style", "outline");
        back.onClick = [this] { if (onBackToVocal) onBackToVocal(); };
        addAndMakeVisible (back);
    }

    void setLang (Lang l) { lang = l; back.setButtonText (tr ("switchToVocal", lang)); repaint(); }
    void sync() { if (! name.hasKeyboardFocus (true)) name.setText (p.getLinkName(), dontSendNotification); }

    void paint (Graphics& g) override
    {
        g.fillAll (col::bg);
        drawPanel (g, panel);
        const float x = panel.getX() + 32, w = panel.getWidth() - 64;
        g.setFont (sans (30.0f, true)); g.setColour (col::text);
        g.drawText (tr ("linkTitle", lang), (int) x, (int) panel.getY() + 28, (int) w, 40, Justification::centredLeft);
        drawParagraph (g, tr ("linkBody", lang), { x, panel.getY() + 76, std::min (w, 700.0f), 60 }, sans (14.0f), col::muted);
        g.setFont (sans (12.0f)); g.setColour (col::muted);
        g.drawText (tr ("linkName", lang), (int) x, name.getY() - 22, 400, 18, Justification::centredLeft);

        // status
        const int idx = p.getOwnSlot();
        bool active = false;
        if (idx >= 0)
        {
            auto& sl = link::Registry::get().slot (idx);
            active = sl.enabled.load() != 0 && Time::getMillisecondCounterHiRes() - sl.vocalStamp.load() < 500.0;
        }
        const float sy = (float) name.getBottom() + 26;
        g.setColour (active ? col::green : col::muted);
        g.fillEllipse (x, sy + 4, 10, 10);
        g.setFont (sans (14.0f, true)); g.setColour (col::text);
        g.drawText (tr (active ? "linkActive" : "linkWaiting", lang), (int) x + 20, (int) sy, (int) w - 20, 18, Justification::centredLeft);

        // how much each band of this track is turned down
        auto meters = Rectangle<float> (x, sy + 40, w, panel.getBottom() - sy - 140);
        g.setColour (col::bg); g.fillRoundedRectangle (meters, 8);
        const float bw = meters.getWidth() / (float) link::numBands;
        for (int b = 0; b < link::numBands; ++b)
        {
            const float red = idx >= 0 ? std::max (link::Registry::get().slot (idx).reductionDb[(size_t) b].load(),
                                                   link::Registry::get().slot (idx).broadbandDb.load()) : 0.0f;
            sm[b] += 0.3f * (red - sm[b]);
            auto c = Rectangle<float> (meters.getX() + b * bw + 10, meters.getY() + 14, bw - 20, meters.getHeight() - 44);
            g.setColour (col::panel); g.fillRoundedRectangle (c, 4);
            g.setColour (Colour (0xfffb923c).withAlpha (0.85f));
            g.fillRoundedRectangle (c.withHeight (c.getHeight() * jlimit (0.0f, 1.0f, sm[b] / 12.0f)), 4);
            g.setFont (mono (10.0f)); g.setColour (col::muted);
            const float f = link::bandCentres[b];
            g.drawText (f >= 1000.f ? String (f / 1000.f, 1) + "k" : String (roundToInt (f)), Rectangle<float> (c.getX(), c.getBottom() + 6, c.getWidth(), 12), Justification::centred);
            if (sm[b] > 0.3f)
            {
                g.setColour (col::text);
                g.drawText (String::fromUTF8 ("\xe2\x88\x92") + String (sm[b], 1), Rectangle<float> (c.getX(), c.getY() + 4, c.getWidth(), 12), Justification::centred);
            }
        }
        g.setFont (sans (12.0f)); g.setColour (col::muted);
        g.drawText (tr ("beatDucked", lang), meters.withHeight (14).translated (0, -18).toNearestInt(), Justification::centredLeft);
        drawParagraph (g, tr ("linkInProcess", lang), { x, panel.getBottom() - 46, w - 320, 40 }, sans (12.0f), col::muted);
    }

    void resized() override
    {
        panel = getLocalBounds().toFloat().reduced (20);
        name.setBounds ((int) panel.getX() + 32, (int) panel.getY() + 170, 360, 34);
        back.setBounds ((int) panel.getRight() - 32 - 280, (int) panel.getBottom() - 32 - 40, 280, 40);
    }

private:
    VocalizerProcessor& p;
    Lang lang = Lang::EN;
    Rectangle<float> panel;
    TextEditor name;
    TextButton back;
    float sm[link::numBands] {};
};

// ------------------------------------------------------------------------------------------------
// Content: the whole 1200 x 760 window (scaled by the editor)
// ------------------------------------------------------------------------------------------------
class Content : public Component, private Timer, private ValueTree::Listener
{
public:
    explicit Content (VocalizerProcessor& proc) : p (proc), detail (proc), side (proc), page (proc), linkView (proc)
    {
        auto setupSeg = [this] (TextButton& b, int group)
        {
            b.setClickingTogglesState (true);
            b.setRadioGroupId (group);
            b.getProperties().set ("style", "ghost");
            b.getProperties().set ("fontSize", 12.0);
            addAndMakeVisible (b);
        };
        setupSeg (simpleBtn, 1); setupSeg (advBtn, 1);
        setupSeg (enBtn, 2); setupSeg (czBtn, 2);
        setupSeg (dbBtn, 3); setupSeg (lufsBtn, 3);
        dbBtn.setButtonText ("dBFS"); lufsBtn.setButtonText ("LUFS");
        dbBtn.onClick = [this] { if (dbBtn.getToggleState()) setUi ("units", 0); };
        lufsBtn.onClick = [this] { if (lufsBtn.getToggleState()) setUi ("units", 1); };
        enBtn.setButtonText ("EN"); czBtn.setButtonText ("CZ");
        simpleBtn.onClick = [this] { if (simpleBtn.getToggleState()) setUi ("advanced", false); };
        advBtn.onClick = [this] { if (advBtn.getToggleState()) setUi ("advanced", true); };
        enBtn.onClick = [this] { if (enBtn.getToggleState()) setUi ("lang", 0); };
        czBtn.onClick = [this] { if (czBtn.getToggleState()) setUi ("lang", 1); };

        helpBtn.setClickingTogglesState (true);
        helpBtn.getProperties().set ("bold", true);
        helpBtn.onClick = [this] { setUi ("help", helpBtn.getToggleState()); };
        addAndMakeVisible (helpBtn);

        addAndMakeVisible (bypassBtn);
        bypassAtt = std::make_unique<ButtonAtt> (p.apvts, id::bypass, bypassBtn);

        updateBtn.setButtonText ("UPDATE");
        updateBtn.setColour (TextButton::buttonColourId, col::amber);
        updateBtn.setColour (TextButton::textColourOffId, col::bg);
        updateBtn.getProperties().set ("style", "solid");
        updateBtn.getProperties().set ("bold", true);
        updateBtn.getProperties().set ("fontSize", 11.0);
        updateBtn.onClick = [this] { offerUpdate(); };
        addChildComponent (updateBtn);
        checkForUpdateOnce();

        for (int m = 0; m < NumModules; ++m)
        {
            tiles[(size_t) m] = std::make_unique<ModuleTile> (p, m, [this] (int sel) { setUi ("selected", sel); });
            addAndMakeVisible (*tiles[(size_t) m]);
        }
        addAndMakeVisible (detail);
        addAndMakeVisible (side);
        side.onReanalyze = [this] { forcePage = true; p.startCapture(); refresh(); };
        side.onCloseHelp = [this] { setUi ("help", false); };
        addChildComponent (page);
        page.onLeave = [this]
        {
            p.cancelCapture();
            if (! p.getAnalysis().valid)
            {
                p.uiState.setProperty ("skipped", true, nullptr);
                p.applyAuto (true);
            }
            forcePage = false;
            refresh();
        };

        page.onUseAsLink = [this]
        {
            p.setLinkMode (true);
            p.uiState.setProperty ("skipped", true, nullptr);
            forcePage = false;
            refresh();
        };
        addChildComponent (linkView);
        linkView.onBackToVocal = [this] { p.setLinkMode (false); refresh(); };

        p.uiState.addListener (this);
        if (! p.isLinkMode() && p.needsAnalysisPage() && p.getCaptureState() == VocalizerProcessor::CaptureState::Idle)
            p.startCapture();
        refresh();
        startTimerHz (30);
    }

    ~Content() override { p.uiState.removeListener (this); }

    void paint (Graphics& g) override
    {
        g.fillAll (col::bg);
        g.setColour (col::header);
        g.fillRect (0, 0, getWidth(), 56);
        g.setColour (col::borderDim);
        g.drawHorizontalLine (55, 0, (float) getWidth());

        drawLogo (g, { 20, 15, 26, 26 });
        g.setFont (sans (17.0f, true)); g.setColour (col::text);
        g.drawText ("V O C A L I Z E R", 56, 14, 170, 28, Justification::centredLeft);
       #ifdef VOCALIZER_VERSION
        g.setFont (mono (10.0f)); g.setColour (col::muted);
        g.drawText (String ("v") + VOCALIZER_VERSION, 186, 22, 60, 14, Justification::centredLeft);
       #endif

        // segmented backgrounds
        for (auto* pair : { &segView, &segLang, &segUnits })
        {
            if (pair == &segView && p.isLinkMode()) continue;
            g.setColour (col::panel); g.fillRoundedRectangle (pair->toFloat(), 8);
            g.setColour (col::border); g.drawRoundedRectangle (pair->toFloat().reduced (0.5f), 8, 1);
        }

        // meters
        const bool lufs = p.unitsLufs();
        auto meter = [&g, lufs] (int x, const String& label, float peak, float loud, Colour c)
        {
            const float v = lufs ? loud : dsp::gainToDb (peak);
            const float frac = jlimit (0.0f, 1.0f, (v + 60.0f) / 60.0f);
            g.setFont (mono (11.0f)); g.setColour (col::muted);
            g.drawText (label, x, 20, 28, 16, Justification::centredLeft);
            auto bar = Rectangle<float> ((float) x + 28, 25, 50, 6);
            g.setColour (col::borderDim); g.fillRoundedRectangle (bar, 3);
            g.setColour (! lufs && v > -0.5f ? col::amber : c); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * frac), 3);
            g.setColour (col::text);
            g.drawText (v > -99.0f ? String (v, 1) : String ("-inf"), x + 82, 20, 42, 16, Justification::centredLeft);
        };
        meter (meterX, "IN", inSm, inLufsSm, col::accent);
        meter (meterX + 124, "OUT", outSm, outLufsSm, col::accentLt);
    }

    void resized() override
    {
        segView = { 300, 11, 224, 34 };
        simpleBtn.setBounds (segView.reduced (3).removeFromLeft (108));
        advBtn.setBounds (segView.reduced (3).removeFromRight (108));
        segUnits = { 534, 11, 116, 34 };
        dbBtn.setBounds (segUnits.reduced (3).removeFromLeft (54));
        lufsBtn.setBounds (segUnits.reduced (3).removeFromRight (54));
        meterX = 662;
        segLang = { 912, 11, 80, 34 };
        enBtn.setBounds (segLang.reduced (3).removeFromLeft (36));
        czBtn.setBounds (segLang.reduced (3).removeFromRight (36));
        helpBtn.setBounds (1000, 11, 132, 34);
        bypassBtn.setBounds (1140, 11, 40, 34);
        updateBtn.setBounds (226, 15, 66, 26);

        // one grid: 20 px margins, 10 px between tiles, 16 px between panels
        constexpr int margin = 20, gap = 10, tileY = 76, tileH = 168, sideW = 290;
        const int tileW = (getWidth() - 2 * margin - (NumModules - 1) * gap) / NumModules;
        const int rowW = tileW * NumModules + gap * (NumModules - 1);
        const int x0 = (getWidth() - rowW) / 2;
        for (int m = 0; m < NumModules; ++m)
            tiles[(size_t) m]->setBounds (x0 + m * (tileW + gap), tileY, tileW, tileH);
        const int panelY = tileY + tileH + 14, panelH = getHeight() - panelY - margin;
        detail.setBounds (x0, panelY, rowW - sideW - 16, panelH);
        side.setBounds (x0 + rowW - sideW, panelY, sideW, panelH);
        page.setBounds (0, 56, getWidth(), getHeight() - 56);
        linkView.setBounds (0, 56, getWidth(), getHeight() - 56);
    }

private:
    void setUi (const char* key, const var& v)
    {
        p.uiState.setProperty (key, v, nullptr);
        refresh();
    }

    void valueTreePropertyChanged (ValueTree&, const Identifier& prop) override
    {
        if (prop.toString() == "analysisDone") forcePage = false;
        refresh();
    }

    void refresh()
    {
        const Lang lang = p.getLang();
        const bool adv = p.uiState.getProperty ("advanced", false);
        const bool help = p.uiState.getProperty ("help", false);
        const int sel = jlimit (0, NumModules - 1, (int) p.uiState.getProperty ("selected", (int) EQ));

        simpleBtn.setButtonText (tr ("simple", lang));
        advBtn.setButtonText (tr ("advanced", lang));
        simpleBtn.setToggleState (! adv, dontSendNotification);
        advBtn.setToggleState (adv, dontSendNotification);
        enBtn.setToggleState (lang == Lang::EN, dontSendNotification);
        czBtn.setToggleState (lang == Lang::CZ, dontSendNotification);
        dbBtn.setToggleState (! p.unitsLufs(), dontSendNotification);
        lufsBtn.setToggleState (p.unitsLufs(), dontSendNotification);
        dbBtn.setTooltip (tr ("unitsTip", lang));
        lufsBtn.setTooltip (tr ("unitsTip", lang));
        helpBtn.setButtonText ("?  " + tr ("help", lang));
        helpBtn.setToggleState (help, dontSendNotification);
        bypassBtn.setTooltip (tr ("bypass", lang));

        for (int m = 0; m < NumModules; ++m)
        {
            tiles[(size_t) m]->setSelected (m == sel);
            tiles[(size_t) m]->setHelp (help);
            tiles[(size_t) m]->setLang (lang);
        }
        if (sel != shownModule || adv != shownAdv || lang != shownLang)
        {
            detail.rebuild (sel, adv, lang);
            shownModule = sel; shownAdv = adv; shownLang = lang;
        }
        side.setState (help, sel, lang);
        detail.repaint();
        side.syncCharacter();
        page.setLang (lang);

        const bool linkMode = p.isLinkMode();
        const bool showPage = ! linkMode && (forcePage || p.needsAnalysisPage()
                              || p.getCaptureState() == VocalizerProcessor::CaptureState::Analysing);
        page.setVisible (showPage);
        linkView.setVisible (linkMode);
        linkView.setLang (lang);
        for (auto* c : std::initializer_list<Component*> { &simpleBtn, &advBtn, &helpBtn, &detail, &side })
            c->setVisible (! linkMode);
        for (auto& t : tiles) t->setVisible (! linkMode);
        repaint();
    }

    void timerCallback() override
    {
        if (! updateShown && updateCheckState().load() == 2 && sessionUpdate().version.isNotEmpty())
        {
            updateShown = true;
            updateBtn.setTooltip (tr ("updateTip", p.getLang()) + ": " + sessionUpdate().version);
            updateBtn.setVisible (true);
        }
        inSm = std::max (p.inPeak.load(), inSm * 0.85f);
        outSm = std::max (p.outPeak.load(), outSm * 0.85f);
        inLufsSm += 0.3f * (p.inLoud.momentary.load() - inLufsSm);
        outLufsSm += 0.3f * (p.outLoud.momentary.load() - outLufsSm);
        repaint (meterX, 10, 250, 36);

        if (linkView.isVisible())
        {
            linkView.repaint();
            if (++slow % 15 == 0) linkView.sync();
        }
        else if (page.isVisible())
            page.tick();
        else
        {
            detail.tick();
            detail.repaint();
            if (++slow % 6 == 0)
            {
                for (auto& t : tiles) t->repaint();
                side.syncCharacter();
                side.repaint();
            }
        }
    }

    void offerUpdate()
    {
        const Lang lang = p.getLang();
        const auto& upd = sessionUpdate();
        auto body = tr ("updateBody", lang).replace ("%NEW%", upd.version).replace ("%OLD%", VOCALIZER_VERSION);
        auto opts = MessageBoxOptions().withIconType (MessageBoxIconType::InfoIcon)
                        .withTitle (tr ("updateTitle", lang) + " " + upd.version)
                        .withMessage (body)
                        .withButton (tr ("download", lang)).withButton (tr ("later", lang))
                        .withAssociatedComponent (this);
        Component::SafePointer<Content> safe (this);
        AlertWindow::showAsync (opts, [safe] (int result)
        {
            if (safe == nullptr || result != 1) return;
            const auto info = sessionUpdate();
            if (info.assetUrl.isEmpty()) { URL (info.pageUrl).launchInDefaultBrowser(); return; }
            safe->updateBtn.setButtonText (tr ("downloading", safe->p.getLang()));
            safe->updateBtn.setEnabled (false);
            const auto target = File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Downloads").getChildFile (info.assetName);
            Thread::launch ([safe, target, info]
            {
                target.getParentDirectory().createDirectory();
                bool ok = false;
                if (auto in = URL (info.assetUrl).createInputStream (URL::InputStreamOptions (URL::ParameterHandling::inAddress)
                                                                       .withConnectionTimeoutMs (15000)))
                {
                    target.deleteFile();
                    FileOutputStream out (target);
                    ok = out.openedOk() && out.writeFromInputStream (*in, -1) > 0;
                }
                MessageManager::callAsync ([safe, target, ok, info]
                {
                    if (safe != nullptr)
                    {
                        safe->updateBtn.setButtonText ("UPDATE");
                        safe->updateBtn.setEnabled (true);
                    }
                    if (ok && target.existsAsFile()) target.revealToUser();
                    else URL (info.pageUrl).launchInDefaultBrowser();
                });
            });
        });
    }

    VocalizerProcessor& p;
    TextButton updateBtn;
    bool updateShown = false;
    TextButton simpleBtn, advBtn, enBtn, czBtn, dbBtn, lufsBtn, helpBtn;
    PowerButton bypassBtn;
    std::unique_ptr<ButtonAtt> bypassAtt;
    std::array<std::unique_ptr<ModuleTile>, NumModules> tiles;
    DetailPanel detail;
    SidePanel side;
    AnalysisPage page;
    LinkView linkView;
    Rectangle<int> segView, segLang, segUnits;
    int meterX = 712, slow = 0;
    float inSm = 0, outSm = 0, inLufsSm = -100, outLufsSm = -100;
    bool forcePage = false;
    int shownModule = -1;
    bool shownAdv = false;
    Lang shownLang = Lang::EN;
};
} // namespace nv::ui

// ------------------------------------------------------------------------------------------------
VocalizerEditor::VocalizerEditor (VocalizerProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    content = std::make_unique<Content> (p);
    addAndMakeVisible (*content);
    content->setBounds (0, 0, baseW, baseH);

    setResizable (true, true);
    setResizeLimits (baseW * 6 / 10, baseH * 6 / 10, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW * 85 / 100, baseH * 85 / 100);
}

VocalizerEditor::~VocalizerEditor()
{
    content.reset();
    setLookAndFeel (nullptr);
}

void VocalizerEditor::paint (Graphics& g) { g.fillAll (col::bg); }

void VocalizerEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content->setTransform (AffineTransform::scale (scale));
}
