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
struct UpdateInfo { String version, pageUrl, assetUrl, assetName, notes; };

// short plain-text "what's new" from the release notes (markdown): the bullet lines of the first list
static String releaseHighlights (const String& md)
{
    StringArray lines, out;
    lines.addLines (md);
    for (auto l : lines)
    {
        l = l.trim();
        if (! (l.startsWith ("- ") || l.startsWith ("* "))) { if (! out.isEmpty() && l.isEmpty()) break; continue; }
        l = l.substring (2).replace ("**", "").replace ("`", "");
        if (l.contains (" / ")) l = l.upToFirstOccurrenceOf (" / ", false, false);   // CZ / EN -> first language
        out.add (String::fromUTF8 ("\xe2\x80\xa2 ") + l.trim());
        if (out.size() >= 6) break;
    }
    return out.joinIntoString ("\n");
}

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
        sessionUpdate() = { fake, "https://github.com/" VOCALIZER_UPDATE_REPO "/releases", {}, {},
                            String::fromUTF8 ("\xe2\x80\xa2 Test release notes") };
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
                info = { tag.trimCharactersAtStart ("vV"), json["html_url"].toString(), {}, {}, releaseHighlights (json["body"].toString()) };
               #if JUCE_MAC
                const String want ("macOS");
               #else
                const String want ("Windows");
               #endif
                // prefer the one-click installer (.pkg / Setup.exe), else the zip
                if (auto* assets = json["assets"].getArray())
                    for (auto& asset : *assets)
                    {
                        const auto name = asset["name"].toString();
                        if (! name.contains (want)) continue;
                        const bool installer = name.endsWithIgnoreCase (".pkg") || name.endsWithIgnoreCase (".exe");
                        const bool haveInstaller = info.assetName.endsWithIgnoreCase (".pkg") || info.assetName.endsWithIgnoreCase (".exe");
                        if (installer || (! haveInstaller && info.assetName.isEmpty()))
                        {
                            info.assetUrl = asset["browser_download_url"].toString();
                            info.assetName = name;
                        }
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

static String paramText (VocalizerProcessor& p, const String& pid)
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
// Names of chain items: core modules by their module name, extra effects by type + number
// ("EQ 2" is the second EQ in the chain, the core EQ being the first)
// ------------------------------------------------------------------------------------------------
static int coreModuleOfType (int type)
{
    switch (type)
    {
        case FxEQ: return EQ;     case FxComp: return Comp;   case FxDeEss: return DeEss;
        case FxSat: return Sat;   case FxDelay: return Delay; case FxReverb: return Reverb;
        default: return -1;
    }
}

static String itemName (VocalizerProcessor& p, int item, Lang lang)
{
    if (item < slotItemBase) return u8 (moduleText (item, lang).name);
    const int type = p.getSlotType (item - slotItemBase);
    const auto& sp = fxSpec (type);
    int n = coreModuleOfType (type) >= 0 ? 1 : 0;
    for (int it : p.getOrder())
    {
        if (it >= slotItemBase && p.getSlotType (it - slotItemBase) == type) ++n;
        if (it == item) break;
    }
    const String base = u8 (lang == Lang::CZ ? sp.cz : sp.en);
    return n > 1 ? base + " " + String (n) : base;
}

// ------------------------------------------------------------------------------------------------
// Chain tile: name, main knob(s), power switch. Core modules and extra effects alike.
// Tiles can be dragged to change the order of the chain; right-click for duplicate / remove.
// ------------------------------------------------------------------------------------------------
class ChainTile : public Component, public SettableTooltipClient
{
public:
    struct Host
    {
        virtual ~Host() = default;
        virtual void tileSelect (int item) = 0;
        virtual void tileDrag (ChainTile&, const MouseEvent&) = 0;
        virtual void tileDragEnd (ChainTile&, const MouseEvent&) = 0;
        virtual void tileMenu (ChainTile&) = 0;
    };

    ChainTile (VocalizerProcessor& proc, int itemId, Host& h) : p (proc), item (itemId), host (h)
    {
        setComponentID ("tile_" + String (itemId));
        addAndMakeVisible (power);
        if (! isExtra())
        {
            powerAtt = std::make_unique<ButtonAtt> (p.apvts, onParamId (item), power);
            for (auto* d : paramsOf (item))
                if (d->tile) addKnob (d, d->id, d->def);
        }
        else
        {
            const int slot = item - slotItemBase;
            powerAtt = std::make_unique<ButtonAtt> (p.apvts, slotOnId (slot), power);
            const auto& sp = fxSpec (p.getSlotType (slot));
            if (sp.tileParam >= 0)
            {
                const auto& d = sp.params[(size_t) sp.tileParam];
                addKnob (&d, slotParamId (slot, sp.tileParam), fxToNorm (d, d.def));
            }
        }
    }

    const int item;
    bool isExtra() const { return item >= slotItemBase; }
    bool canMove() const { return item != MixFit; }

    void setSelected (bool s) { if (selected != s) { selected = s; repaint(); } }
    void setHelp (bool h) { if (help != h) { help = h; repaint(); } }
    void setLang (Lang l) { lang = l; updateTooltips(); repaint(); }
    void setDragging (bool d) { dragging = d; setAlpha (d ? 0.85f : 1.0f); repaint(); }

    void mouseDown (const MouseEvent& e) override
    {
        dragStarted = false;
        if (e.mods.isPopupMenu()) { host.tileMenu (*this); return; }
        host.tileSelect (item);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! canMove() || e.mods.isPopupMenu()) return;
        if (! dragStarted && e.getDistanceFromDragStart() < 6) return;
        dragStarted = true;
        host.tileDrag (*this, e);
    }
    void mouseUp (const MouseEvent& e) override
    {
        if (dragStarted) host.tileDragEnd (*this, e);
        dragStarted = false;
    }

    void paint (Graphics& g) override
    {
        const bool on = power.getToggleState();
        auto r = getLocalBounds().toFloat();
        drawPanel (g, r, selected || dragging ? col::accent : col::border, selected ? col::panelHi : col::panel);
        if (! on)
        {
            g.setColour (col::bg.withAlpha (0.45f));
            g.fillRoundedRectangle (r, 12.0f);
        }
        // grip: the tile can be moved
        if (canMove())
        {
            g.setColour (col::border.brighter (0.3f));
            for (int i = 0; i < 3; ++i) g.fillEllipse (r.getCentreX() - 9 + i * 7.0f, 5, 3, 3);
        }
        if (isExtra())
        {
            g.setColour (col::accent.withAlpha (0.8f));
            g.fillRoundedRectangle (8, 8, 4, 14, 2);
        }

        g.setFont (sans (13.0f, true));
        g.setColour (col::text);
        auto nameR = Rectangle<float> (6, 11, r.getWidth() - 12, 18);
        const String name = itemName (p, item, lang);
        g.drawFittedText (name, nameR.toNearestInt(), Justification::centred, 1, 0.8f);
        if (! isExtra() && p.isModuleEdited (item))
        {
            const float tw = std::min (nameR.getWidth() - 8, GlyphArrangement::getStringWidth (sans (13.0f, true), name));
            g.setColour (col::amber);
            g.fillEllipse (nameR.getCentreX() + tw * 0.5f + 3, nameR.getCentreY() - 3, 6, 6);
        }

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
            g.drawText (paramText (p, ids[i]), colR.translated (0, 13), Justification::centred);
        }

        if (help)
        {
            const String t = isExtra() ? tr ("extraFx", lang) : u8 (moduleText (item, lang).shortText);
            g.setFont (sans (10.0f)); g.setColour (col::accentLt);
            g.drawFittedText (t, Rectangle<int> (5, (int) labelY + 27, getWidth() - 10, 24), Justification::centredTop, 2, 0.85f);
        }
    }

    void resized() override
    {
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
        power.setBounds (w / 2 - 20, getHeight() - 26, 40, 20);
    }

private:
    void addKnob (const ParamDef* d, const String& pid, float resetValue)
    {
        auto s = std::make_unique<Slider>();
        setupRotary (*s, nullptr);
        s->setDoubleClickReturnValue (true, resetValue);
        s->onDragStart = [this] { host.tileSelect (item); };
        addAndMakeVisible (*s);
        atts.push_back (std::make_unique<SliderAtt> (p.apvts, pid, *s));
        defs.push_back (d);
        ids.push_back (pid);
        knobs.push_back (std::move (s));
    }

    void updateTooltips()
    {
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setTooltip (paramLabel (*defs[i], lang));
        power.setTooltip (itemName (p, item, lang) + " on/off");
        setTooltip (canMove() ? tr ("tileMenuTip", lang) : String());
    }

    VocalizerProcessor& p;
    Host& host;
    bool selected = false, help = false, dragging = false, dragStarted = false;
    Lang lang = Lang::EN;
    float labelY = 94;
    ToggleButton power;
    std::unique_ptr<ButtonAtt> powerAtt;
    std::vector<std::unique_ptr<Slider>> knobs;
    std::vector<std::unique_ptr<SliderAtt>> atts;
    std::vector<const ParamDef*> defs;
    std::vector<String> ids;
};

// ------------------------------------------------------------------------------------------------
// "+" tile: adds an extra effect at the end of the chain
// ------------------------------------------------------------------------------------------------
class AddTile : public Component, public SettableTooltipClient
{
public:
    std::function<void()> onClick;
    void setLang (Lang l) { lang = l; setTooltip (tr ("addFxTip", lang)); repaint(); }
    void mouseEnter (const MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const MouseEvent&) override { over = false; repaint(); }
    void mouseUp (const MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (over ? col::panelHi : col::panel.withAlpha (0.6f));
        g.fillRoundedRectangle (r, 12.0f);
        Path dash;
        PathStrokeType (1.0f).createDashedStroke (dash, [&] { Path q; q.addRoundedRectangle (r.reduced (1.0f), 11.0f); return q; }(),
                                                  std::array<float, 2> { 5.0f, 4.0f }.data(), 2);
        g.setColour (over ? col::accent : col::border.brighter (0.2f));
        g.fillPath (dash);
        const auto c = r.getCentre().translated (0, -12);
        g.setColour (over ? col::accentLt : col::muted);
        g.fillRoundedRectangle (c.x - 11, c.y - 1.5f, 22, 3, 1.5f);
        g.fillRoundedRectangle (c.x - 1.5f, c.y - 11, 3, 22, 1.5f);
        g.setFont (sans (11.0f));
        g.drawFittedText (tr ("addFx", lang), Rectangle<int> (4, (int) c.y + 18, getWidth() - 8, 30), Justification::centredTop, 2, 1.0f);
    }
private:
    Lang lang = Lang::EN;
    bool over = false;
};

// ------------------------------------------------------------------------------------------------
// The row of tiles in processing order (inside a horizontal Viewport)
// ------------------------------------------------------------------------------------------------
class TileStrip : public Component, public ChainTile::Host
{
public:
    static constexpr int tileW = 111, gap = 10, addW = 56, tileH = 168;
    std::function<void (int)> onSelect;

    TileStrip (VocalizerProcessor& proc, Viewport& vp) : p (proc), viewport (vp)
    {
        addAndMakeVisible (addTile);
        addTile.onClick = [this] { showAddMenu(); };
    }

    void rebuild()
    {
        tiles.clear();
        for (int it : p.getOrder()) makeTile (it);
        makeTile (MixFit);
        for (auto& t : tiles) { t->setLang (lang); t->setHelp (help); t->setSelected (t->item == selected); }
        layout();
    }

    String signature() const
    {
        String s;
        for (int it : p.getOrder()) s << it << ":" << (it >= slotItemBase ? p.getSlotType (it - slotItemBase) : 0) << ",";
        return s;
    }

    void setSelected (int item) { selected = item; for (auto& t : tiles) t->setSelected (t->item == item); }
    void setHelp (bool h) { help = h; for (auto& t : tiles) t->setHelp (h); }
    void setLang (Lang l) { lang = l; addTile.setLang (l); for (auto& t : tiles) t->setLang (l); }
    void repaintTiles() { for (auto& t : tiles) t->repaint(); }
    void scrollToItem (int item)
    {
        for (auto& t : tiles)
            if (t->item == item)
            {
                const auto b = t->getBounds();
                const int vx = viewport.getViewPositionX(), vw = viewport.getViewWidth();
                if (b.getX() < vx) viewport.setViewPosition (b.getX() - gap, 0);
                else if (b.getRight() > vx + vw) viewport.setViewPosition (b.getRight() - vw + gap, 0);
            }
    }

    void paintOverChildren (Graphics& g) override
    {
        if (dropX >= 0)
        {
            g.setColour (col::accentLt);
            g.fillRoundedRectangle ((float) dropX - 2, 6, 4, (float) tileH - 12, 2);
        }
    }

    // ---- ChainTile::Host ----
    void tileSelect (int item) override { if (onSelect) onSelect (item); }

    void tileDrag (ChainTile& t, const MouseEvent& e) override
    {
        auto ev = e.getEventRelativeTo (this);
        if (dragTile != &t)
        {
            dragTile = &t;
            grabOffset = ev.getMouseDownX() - t.getX();
            t.setDragging (true);
            t.toFront (false);
        }
        const int x = jlimit (0, getWidth() - tileW, ev.x - grabOffset);
        t.setTopLeftPosition (x, 0);
        dropIndex = indexForX (x + tileW / 2, t.item);
        dropX = xForIndex (dropIndex) - gap / 2;
        auto vpPos = viewport.getLocalPoint (this, ev.getPosition());
        viewport.autoScroll (vpPos.x, vpPos.y, 40, 14);
        repaint();
    }

    void tileDragEnd (ChainTile& t, const MouseEvent&) override
    {
        t.setDragging (false);
        const auto& ord = p.getOrder();
        const int from = (int) (std::find (ord.begin(), ord.end(), t.item) - ord.begin());
        const int to = dropIndex;
        dragTile = nullptr; dropX = -1; dropIndex = -1;
        if (from < (int) ord.size() && to >= 0 && to != from) p.moveItem (from, to);   // rebuild follows via onOrderChanged
        else { layout(); repaint(); }
    }

    void tileMenu (ChainTile& t) override
    {
        PopupMenu m;
        const int item = t.item;
        const auto& ord = p.getOrder();
        const int pos = (int) (std::find (ord.begin(), ord.end(), item) - ord.begin());
        const bool inOrder = pos < (int) ord.size();
        const bool canDup = item >= slotItemBase || (item != Stereo && item != MixFit);
        m.addItem (1, tr ("duplicate", lang), canDup);
        m.addItem (2, tr ("moveLeft", lang), inOrder && pos > 0);
        m.addItem (3, tr ("moveRight", lang), inOrder && pos + 1 < (int) ord.size());
        if (item >= slotItemBase) { m.addSeparator(); m.addItem (4, tr ("remove", lang)); }
        Component::SafePointer<TileStrip> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&t), [safe, item, pos] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& pr = safe->p;
            if (r == 1)
            {
                const int made = pr.duplicateItem (item);
                if (made < 0) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "VOCALIZER", tr ("slotsFull", safe->lang));
                else if (safe->onSelect) safe->onSelect (made);
            }
            else if (r == 2) pr.moveItem (pos, pos - 1);
            else if (r == 3) pr.moveItem (pos, pos + 1);
            else if (r == 4) pr.removeEffect (item);
        });
    }

private:
    void makeTile (int it)
    {
        auto t = std::make_unique<ChainTile> (p, it, *this);
        addAndMakeVisible (*t);
        tiles.push_back (std::move (t));
    }

    int numMovable() const { return (int) p.getOrder().size(); }
    int xForIndex (int i) const { return i * (tileW + gap); }

    int indexForX (int centreX, int draggedItem) const
    {
        // position among the other movable tiles
        int idx = 0;
        for (auto& t : tiles)
        {
            if (t->item == draggedItem || ! t->canMove()) continue;
            if (t->getBounds().getCentreX() < centreX) ++idx;
        }
        return jlimit (0, numMovable() - 1, idx);
    }

    void layout()
    {
        int x = 0;
        for (auto& t : tiles)
        {
            if (t->item == MixFit) continue;
            t->setBounds (x, 0, tileW, tileH);
            x += tileW + gap;
        }
        addTile.setBounds (x, 0, addW, tileH);
        x += addW + gap;
        for (auto& t : tiles)
            if (t->item == MixFit) { t->setBounds (x, 0, tileW, tileH); x += tileW; }
        setSize (std::max (x, viewport.getMaximumVisibleWidth()), tileH);
        // centre the row when it is narrower than the window
        if (x < viewport.getMaximumVisibleWidth())
        {
            const int off = (viewport.getMaximumVisibleWidth() - x) / 2;
            for (auto* c : getChildren()) c->setTopLeftPosition (c->getX() + off, 0);
        }
    }

    void showAddMenu()
    {
        PopupMenu m;
        for (int t = FxEQ; t < NumFxTypes; ++t)
            m.addItem (t, u8 (lang == Lang::CZ ? fxSpec (t).cz : fxSpec (t).en));
        Component::SafePointer<TileStrip> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&addTile), [safe] (int r)
        {
            if (safe == nullptr || r <= 0) return;
            const int made = safe->p.addEffect (r);
            if (made < 0) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "VOCALIZER", tr ("slotsFull", safe->lang));
            else if (safe->onSelect) safe->onSelect (made);
        });
    }

    VocalizerProcessor& p;
    Viewport& viewport;
    std::vector<std::unique_ptr<ChainTile>> tiles;
    AddTile addTile;
    ChainTile* dragTile = nullptr;
    int grabOffset = 0, dropIndex = -1, dropX = -1, selected = EQ;
    bool help = false;
    Lang lang = Lang::EN;
};

// ------------------------------------------------------------------------------------------------
// Segmented switch bound to a stepped parameter (Tube | Overdrive, Sidechain | Frequency)
// ------------------------------------------------------------------------------------------------
class ParamSegment : public Component
{
public:
    ParamSegment (VocalizerProcessor& proc, const String& paramId, std::initializer_list<const char*> labels)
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
    String pid;
    std::vector<std::unique_ptr<TextButton>> buttons;
};

// ------------------------------------------------------------------------------------------------
// Detail panel: picture of what the selected module / effect does + its controls
// ------------------------------------------------------------------------------------------------
class DetailPanel : public Component, public SettableTooltipClient, private ComboBox::Listener
{
public:
    explicit DetailPanel (VocalizerProcessor& proc) : p (proc)
    {
        resetBtn.getProperties().set ("style", "ghost");
        resetBtn.getProperties().set ("fontSize", 12.0);
        resetBtn.setColour (TextButton::textColourOffId, col::accentLt);
        resetBtn.onClick = [this]
        {
            if (slot >= 0) p.resetEffect (item);
            else if (module >= 0) p.resetModuleToAuto (module);
        };
        addAndMakeVisible (resetBtn);
        sourceBox.addListener (this);
        addChildComponent (sourceBox);
        fitAutoBtn.getProperties().set ("style", "solid");
        fitAutoBtn.getProperties().set ("fontSize", 12.0);
        fitAutoBtn.onClick = [this] { p.startFitTune(); repaint(); };
        addChildComponent (fitAutoBtn);
        addBandBtn.getProperties().set ("style", "ghost");
        addBandBtn.getProperties().set ("fontSize", 12.0);
        addBandBtn.setColour (TextButton::textColourOffId, col::accentLt);
        addBandBtn.onClick = [this] { p.addFitBand(); repaint(); };
        addChildComponent (addBandBtn);
        for (const char* t : { "Bell", "Low shelf", "High shelf", "Low cut", "High cut" }) typeBox.addItem (t, typeBox.getNumItems() + 1);
        addChildComponent (typeBox);
        dynBtn.setClickingTogglesState (true);
        dynBtn.getProperties().set ("style", "ghost");
        dynBtn.getProperties().set ("fontSize", 12.0);
        dynBtn.setColour (TextButton::buttonOnColourId, col::accent);
        addChildComponent (dynBtn);
        removeBandBtn.getProperties().set ("style", "ghost");
        removeBandBtn.getProperties().set ("fontSize", 12.0);
        removeBandBtn.onClick = [this] { if (eqPre != nullptr && selBand >= 0) { p.removeEqBand (eqPre, selBand); selBand = std::max (0, selBand - 1); rebuildEq(); } };
        addChildComponent (removeBandBtn);
    }

    void rebuild (int newItem, bool advanced, Lang l)
    {
        if (newItem != item) selBand = 0;
        item = newItem; adv = advanced; advRequested = advanced; lang = l;
        slot = item >= slotItemBase ? item - slotItemBase : -1;
        module = slot >= 0 ? -1 : item;
        if (module == MixFit) adv = true;     // Mix fit always shows its compressor knobs
        eqPre = module == EQ ? "eq" : module == Tone ? "te" : nullptr;
        if (eqPre != nullptr) adv = true;     // parametric EQ: the selected band's knobs
        fxType = slot >= 0 ? p.getSlotType (slot) : FxNone;
        atts.clear(); sliders.clear(); shown.clear(); shownIds.clear();
        bigAtt.reset(); bigKnob.reset(); segment.reset(); bigDef = nullptr;
        specPre.clear(); specPost.clear();
        resetBtn.setButtonText (tr (slot >= 0 ? "resetFx" : "resetAuto", lang));

        typeAtt.reset(); dynAtt.reset();
        typeBox.setVisible (false); dynBtn.setVisible (false); removeBandBtn.setVisible (false);
        if (eqPre != nullptr)
        {
            const int nb = eqCount();
            selBand = nb == 0 ? -1 : jlimit (0, nb - 1, selBand);
            if (selBand >= 0)
            {
                for (auto* f : { "freq", "gain", "q", "range", "thr" })
                {
                    const auto pid = eqParamId (eqPre, selBand, f);
                    shown.push_back (findDef (pid)); shownIds.push_back (pid);
                }
                typeAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, eqParamId (eqPre, selBand, "type"), typeBox);
                dynAtt = std::make_unique<ButtonAtt> (p.apvts, eqParamId (eqPre, selBand, "dyn"), dynBtn);
                typeBox.setVisible (true); dynBtn.setVisible (true); removeBandBtn.setVisible (true);
                dynBtn.setButtonText (tr ("dynamic", lang));
                dynBtn.setTooltip (tr ("dynTip", lang));
                removeBandBtn.setButtonText (tr ("removeBand", lang));
            }
            const auto mixId = eqParamId (eqPre, -1, "mix");
            shown.push_back (findDef (mixId)); shownIds.push_back (mixId);
        }
        else if (slot < 0)
        {
            for (auto* d : paramsOf (module))
                if ((adv || d->simple) && d->unit != Unit::SatType && d->unit != Unit::FitMode && d->unit != Unit::OnOff && d->unit != Unit::Count
                    && ! String (d->id).startsWith ("mf_x") && ! String (d->id).startsWith ("mf_l"))
                    { shown.push_back (d); shownIds.push_back (d->id); }
        }
        else
        {
            const auto& sp = fxSpec (fxType);
            for (int j = 0; j < (int) sp.params.size(); ++j)
            {
                const auto& d = sp.params[(size_t) j];
                if ((adv || d.simple) && d.unit != Unit::SatType)
                    { shown.push_back (&d); shownIds.push_back (slotParamId (slot, j)); }
            }
        }

        for (size_t i = 0; i < shown.size(); ++i)
        {
            auto* d = shown[i];
            const float resetTo = slot >= 0 ? fxToNorm (*d, d->def) : d->def;
            auto s = std::make_unique<Slider>();
            if (adv) setupRotary (*s, nullptr);
            else
            {
                s->setSliderStyle (Slider::LinearHorizontal);
                s->setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
            }
            s->setDoubleClickReturnValue (true, resetTo);
            addAndMakeVisible (*s);
            atts.push_back (std::make_unique<SliderAtt> (p.apvts, shownIds[i], *s));
            sliders.push_back (std::move (s));
        }

        if (module == Sat)    segment = std::make_unique<ParamSegment> (p, "st_type", std::initializer_list<const char*> { "Tube", "Overdrive" });
        if (fxType == FxSat)  segment = std::make_unique<ParamSegment> (p, slotParamId (slot, 1), std::initializer_list<const char*> { "Tube", "Overdrive" });
        if (segment) addAndMakeVisible (*segment);
        if (module != MixFit) setTooltip ({});
        sourceBox.setVisible (module == MixFit);
        fitAutoBtn.setVisible (module == MixFit);
        fitAutoBtn.setTooltip (tr ("fitAutoTip", lang));
        addBandBtn.setVisible (module == MixFit);
        addBandBtn.setButtonText (tr ("addBand", lang));
        addBandBtn.setTooltip (tr ("addBandTip", lang));
        if (module == MixFit) refreshSources (true);

        auto makeBig = [this] (const ParamDef* d, const String& pid, float resetTo)
        {
            bigDef = d; bigId = pid;
            bigKnob = std::make_unique<Slider>();
            setupRotary (*bigKnob, nullptr);
            bigKnob->setDoubleClickReturnValue (true, resetTo);
            bigKnob->setColour (Slider::backgroundColourId, col::panel);
            addAndMakeVisible (*bigKnob);
            bigAtt = std::make_unique<SliderAtt> (p.apvts, pid, *bigKnob);
        };
        if (module == DeEss || module == Comp || module == Sat || module == Delay || module == Stereo)
        {
            for (auto* d : paramsOf (module))
                if (d->tile) { makeBig (d, d->id, d->def); break; }
        }
        if (slot >= 0 && fxType != FxEQ && fxType != FxReverb)
        {
            const auto& sp = fxSpec (fxType);
            if (sp.tileParam >= 0)
            {
                const auto& d = sp.params[(size_t) sp.tileParam];
                makeBig (&d, slotParamId (slot, sp.tileParam), fxToNorm (d, d.def));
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
        else if (module == Tone)
        {
            computeSpectrum (p.chain.tapPreTone, specPre);
            computeSpectrum (p.chain.tapPostTone, specPost);
        }
        if (eqPre != nullptr && selBand >= 0 && sliders.size() >= 5)
        {
            const int t = roundToInt (get (eqParamId (eqPre, selBand, "type").toRawUTF8()));
            const bool gainT = dsp::ParamEq::hasGain (t), dyn = get (eqParamId (eqPre, selBand, "dyn").toRawUTF8()) > 0.5f;
            sliders[1]->setEnabled (gainT);
            dynBtn.setEnabled (gainT);
            sliders[3]->setEnabled (gainT && dyn);
            sliders[4]->setEnabled (gainT && dyn);
        }
        if (eqPre != nullptr && selBand >= eqCount()) rebuildEq();
        else if (fxType == FxEQ)
        {
            computeSpectrum (p.chain.fx[slot].tapPre, specPre);
            computeSpectrum (p.chain.fx[slot].tapPost, specPost);
        }
        if (segment && ++slowTick % 10 == 0) segment->sync();
        if (module == MixFit && slowTick % 15 == 0) refreshSources (false);
        if (module == MixFit)
        {
            const bool linked = p.getLinkTargetSlot() >= 0;
            fitAutoBtn.setVisible (linked);
            addBandBtn.setVisible (linked);
            addBandBtn.setEnabled (p.getFitBandCount() < link::maxFit);
            setTooltip (tr ("msTip", lang));
        }
    }

    void paint (Graphics& g) override
    {
        drawPanel (g, getLocalBounds().toFloat());
        if (module < 0 && slot < 0) return;

        g.setFont (sans (20.0f, true));
        g.setColour (col::text);
        const String title = itemName (p, item, lang);
        g.drawText (title, pad, 16, 300, 30, Justification::centredLeft);
        const float tw = GlyphArrangement::getStringWidth (sans (20.0f, true), title);
        const bool isEq = module == EQ || module == Tone || fxType == FxEQ;
        if (module != MixFit && ! isEq)
        {
            g.setFont (sans (13.0f));
            g.setColour (col::muted);
            g.drawText (slot >= 0 ? tr ("extraFx", lang) : u8 (moduleText (module, lang).shortText),
                        (int) (pad + tw + 12), 16, 300, 30, Justification::centredLeft);
        }
        if (isEq) drawEqLegend (g);
        if (module == MixFit)
        {
            g.setFont (sans (12.0f)); g.setColour (col::muted);
            g.drawText (tr ("source", lang), sourceBox.getX() - 56, 16, 50, 30, Justification::centredRight);
        }

        g.setColour (col::bg);
        g.fillRoundedRectangle (visual, 8.0f);
        nodes.clear();
        if (eqPre != nullptr) drawParamEq (g);
        else if (fxType == FxEQ) drawFxEq (g);
        else if (module == Reverb) drawReverbEq (g);
        else if (fxType == FxReverb) drawFxReverb (g);
        else if (module == Input) drawInput (g);
        else if (module == MixFit) drawFit (g);
        else drawPlain (g);

        if (eqPre != nullptr)
        {
            g.setFont (sans (13.0f, true)); g.setColour (col::text);
            if (selBand >= 0)
                g.drawText (tr ("bandN", lang) + " " + String (selBand + 1), pad, typeBox.getY(), 84, 26, Justification::centredLeft);
            g.setFont (sans (11.5f)); g.setColour (col::muted);
            g.drawText (tr ("eqNoBand", lang), removeBandBtn.getRight() + 16, typeBox.getY(), getWidth() - removeBandBtn.getRight() - 16 - pad, 26,
                        Justification::centredRight);
        }

        // labels + values of the controls
        for (size_t i = 0; i < sliders.size(); ++i)
        {
            auto sb = sliders[i]->getBounds().toFloat();
            if (adv)
            {
                const float lw = std::max (64.0f, colW);
                auto lr = Rectangle<float> (sb.getCentreX() - lw * 0.5f, sb.getBottom() + 3, lw, 14);
                g.setFont (sans (11.0f)); g.setColour (col::muted);
                g.drawFittedText (paramLabel (*shown[i], lang), lr.toNearestInt(), Justification::centred, 1, 0.75f);
                g.setFont (mono (12.0f)); g.setColour (col::text);
                g.drawText (paramText (p, shownIds[i]), lr.translated (0, 15), Justification::centred);
            }
            else
            {
                g.setFont (sans (13.0f)); g.setColour (col::text);
                g.drawText (paramLabel (*shown[i], lang), Rectangle<float> ((float) pad, sb.getY(), labelW, sb.getHeight()), Justification::centredLeft);
                g.setFont (mono (13.0f));
                g.drawText (paramText (p, shownIds[i]), Rectangle<float> ((float) getWidth() - pad - valueW, sb.getY(), valueW, sb.getHeight()), Justification::centredRight);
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

        const int count = (int) sliders.size();
        const bool twoRows = adv && count > 9;
        visual = Rectangle<float> ((float) pad, 58, (float) w - 2 * pad, module == MixFit ? 262.0f : twoRows ? 190.0f : 210.0f);
        if (bigKnob)
            bigKnob->setBounds ((int) visual.getCentreX() - 170, (int) visual.getCentreY() - 65, 130, 130);
        fitAutoBtn.setBounds ((int) visual.getRight() - 20 - 150, (int) visual.getY() + 12, 150, 26);
        addBandBtn.setBounds (fitAutoBtn.getX() - 10 - 100, fitAutoBtn.getY(), 100, 26);

        int top = (int) visual.getBottom() + 14;
        if (eqPre != nullptr)
        {
            const int y = top - 2;
            typeBox.setBounds (pad + 86, y, 130, 26);
            dynBtn.setBounds (typeBox.getRight() + 8, y, 100, 26);
            removeBandBtn.setBounds (dynBtn.getRight() + 8, y, 130, 26);
            top += 34;
        }
        if (adv)
        {
            const int perRow = twoRows ? (count + 1) / 2 : count;
            colW = (float) std::min (120, (int) visual.getWidth() / std::max (1, perRow));
            for (int i = 0; i < count; ++i)
            {
                const int row = twoRows && i >= perRow ? 1 : 0;
                const int col = row == 1 ? i - perRow : i;
                const int inRow = row == 1 ? count - perRow : perRow;
                const int startX = (int) visual.getCentreX() - (int) colW * inRow / 2;
                sliders[(size_t) i]->setBounds (startX + col * (int) colW + (int) colW / 2 - 25, top + row * 86, 50, 50);
            }
        }
        else
            for (size_t i = 0; i < sliders.size(); ++i)
                sliders[i]->setBounds (pad + (int) labelW + 12, top + (int) i * 44, w - 2 * pad - (int) labelW - (int) valueW - 24, 34);
    }

    // ---------- dragging the points of the EQ graphs ----------
    // plain drag: sideways = frequency, up/down = gain; Alt/Option + drag (or the wheel) = Q
    void mouseMove (const MouseEvent& e) override
    {
        if (module == MixFit)
        {
            const int nb = p.getFitBandCount();
            auto cur = MouseCursor::NormalCursor;
            for (int b = 0; b < nb; ++b)
            {
                if (pillRects[(size_t) b].contains (e.position) || (nb > 1 && closeRects[(size_t) b].contains (e.position))
                    || muteRects[(size_t) b].contains (e.position) || soloRects[(size_t) b].contains (e.position)) cur = MouseCursor::PointingHandCursor;
                else if (colRects[(size_t) b].contains (e.position)) cur = MouseCursor::UpDownResizeCursor;
            }
            for (int i = 0; i + 1 < nb; ++i)
                if (std::abs (e.position.x - xoX[(size_t) i]) < 6 && fitArea.contains (e.position)) cur = MouseCursor::LeftRightResizeCursor;
            setMouseCursor (cur);
            return;
        }
        const int n = hitNode (e.position);
        setMouseCursor (n >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor);
        if (n != hoverNode) { hoverNode = n; repaint(); }
    }
    void mouseExit (const MouseEvent&) override { if (hoverNode >= 0) { hoverNode = -1; repaint(); } }

    void mouseDown (const MouseEvent& e) override
    {
        if (module == MixFit)
        {
            fitDrag = 0;
            const int nb = p.getFitBandCount();
            for (int b = 0; b < nb; ++b)
            {
                if (muteRects[(size_t) b].contains (e.position)) { p.toggleFitMute (b); repaint(); return; }
                if (soloRects[(size_t) b].contains (e.position)) { p.toggleFitSolo (b); repaint(); return; }
                if (closeRects[(size_t) b].contains (e.position) && nb > 1) { p.removeFitBand (b); repaint(); return; }
                if (pillRects[(size_t) b].contains (e.position))
                {
                    if (auto* prm = p.apvts.getParameter (fitBandParamId (b)))
                    {
                        prm->beginChangeGesture();
                        prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f);
                        prm->endChangeGesture();
                    }
                    repaint();
                    return;
                }
            }
            for (int i = 0; i + 1 < nb; ++i)       // crossover lines
                if (std::abs (e.position.x - xoX[(size_t) i]) < 6 && fitArea.contains (e.position))
                {
                    fitDrag = 1; fitDragIndex = i;
                    if (auto* prm = p.apvts.getParameter (fitXoverParamId (i))) prm->beginChangeGesture();
                    return;
                }
            for (int b = 0; b < nb; ++b)           // inside a band: its Limit
                if (colRects[(size_t) b].contains (e.position))
                {
                    fitDrag = 2; fitDragIndex = b;
                    if (auto* prm = p.apvts.getParameter (fitLimitParamId (b))) prm->beginChangeGesture();
                    mouseDrag (e);
                    return;
                }
            return;
        }
        dragNode = hitNode (e.position);
        if (eqPre != nullptr)
        {
            if (e.mods.isPopupMenu()) { eqMenu (dragNode, e.position); dragNode = -1; return; }
            if (dragNode >= 0 && dragNode != selBand) { selBand = dragNode; const int keep = dragNode; rebuildEq(); dragNode = keep; }
        }
        if (dragNode < 0) return;
        dragNodeData = nodes[(size_t) dragNode];
        dragRange = graphRange;
        anchor (e);
        for (auto* np : { &dragNodeData.x, &dragNodeData.y, &dragNodeData.q })
            if (np->valid()) if (auto* prm = p.apvts.getParameter (np->pid)) prm->beginChangeGesture();
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (module == MixFit)
        {
            if (fitDrag == 1)
            {
                const int i = fitDragIndex;
                const float lo = p.getFitEdge (i) * 1.25f, hi = p.getFitEdge (i + 2) / 1.25f;
                const float f = jlimit (std::max (30.0f, lo), std::min (16000.0f, hi), fitFreqAt (e.position.x));
                if (auto* prm = p.apvts.getParameter (fitXoverParamId (i))) prm->setValueNotifyingHost (prm->convertTo0to1 (f));
            }
            else if (fitDrag == 2)
            {
                const auto& c = colRects[(size_t) fitDragIndex];
                const float lim = jlimit (0.0f, 12.0f, (e.position.y - c.getY()) / c.getHeight() * fitScale);
                if (auto* prm = p.apvts.getParameter (fitLimitParamId (fitDragIndex)))
                    prm->setValueNotifyingHost (prm->convertTo0to1 (std::round (lim * 10.0f) / 10.0f));
            }
            repaint();
            return;
        }
        if (dragNode < 0) return;
        const bool alt = e.mods.isAltDown();
        if (alt != altMode) anchor (e);       // switching mode mid-drag continues from where the point is
        const auto v = graphArea();
        const float dx = e.position.x - anchorPos.x, dy = e.position.y - anchorPos.y;
        auto& nd = dragNodeData;
        if (alt)
        {
            if (nd.q.valid())
                npSet (nd.q, anchorQ * std::pow (2.0f, -dy / 45.0f));   // up = narrower (higher Q)
        }
        else
        {
            if (nd.x.valid())
                npSet (nd.x, anchorX * std::pow (10.0f, 3.0f * dx / v.getWidth()));
            if (nd.y.valid())
            {
                const float scale = nd.yScale > 0.01f ? nd.yScale : 1.0f;    // EQ Mix scales the gains
                npSet (nd.y, anchorY - dy / (v.getHeight() * 0.5f) * dragRange / scale);
            }
        }
        repaint();
    }

    void mouseUp (const MouseEvent&) override
    {
        if (module == MixFit && fitDrag != 0)
        {
            const String pid = fitDrag == 1 ? fitXoverParamId (fitDragIndex) : fitLimitParamId (fitDragIndex);
            if (auto* prm = p.apvts.getParameter (pid)) prm->endChangeGesture();
            fitDrag = 0;
            return;
        }
        if (dragNode >= 0)
            for (auto* np : { &dragNodeData.x, &dragNodeData.y, &dragNodeData.q })
                if (np->valid()) if (auto* prm = p.apvts.getParameter (np->pid)) prm->endChangeGesture();
        dragNode = -1;
        repaint();
    }

    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        const int n = hitNode (e.position);
        if (n < 0 || ! nodes[(size_t) n].q.valid()) { Component::mouseWheelMove (e, w); return; }
        const auto& q = nodes[(size_t) n].q;
        if (auto* prm = p.apvts.getParameter (q.pid))
        {
            prm->beginChangeGesture();
            npSet (q, npGet (q) * std::pow (2.0f, (w.deltaY + w.deltaX) * (w.isReversed ? -1.0f : 1.0f) * 1.5f));
            prm->endChangeGesture();
        }
        repaint();
    }

    void mouseDoubleClick (const MouseEvent& e) override
    {
        const int n = hitNode (e.position);
        if (n < 0 && eqPre != nullptr && graphArea().contains (e.position)) { addEqBandAt (e.position); return; }
        if (n < 0) return;
        const auto nd = nodes[(size_t) n];
        for (auto* np : { &nd.x, &nd.y, &nd.q })
            if (np->valid())
                if (auto* prm = p.apvts.getParameter (np->pid))
                {
                    prm->beginChangeGesture();
                    npSet (*np, npDef (*np)->def);
                    prm->endChangeGesture();
                }
    }

private:
    // a graph point controls up to three parameters (core: real units, extra slot: 0..1 + spec)
    struct NodeParam
    {
        String pid; const ParamDef* fx = nullptr;
        bool valid() const { return pid.isNotEmpty(); }
    };
    struct NodeData { float px = 0, py = 0; NodeParam x, y, q; float yScale = 1; String label; };

    NodeParam core (const String& id) const { return { id, nullptr }; }
    NodeParam fxp (int j) const { return { slotParamId (slot, j), &fxSpec (fxType).params[(size_t) j] }; }
    const ParamDef* npDef (const NodeParam& n) const { return n.fx != nullptr ? n.fx : findDef (n.pid); }
    float npGet (const NodeParam& n) const
    {
        const float raw = p.apvts.getRawParameterValue (n.pid)->load();
        return n.fx != nullptr ? fxToValue (*n.fx, raw) : raw;
    }
    void npSet (const NodeParam& n, float v)
    {
        auto* d = npDef (n);
        if (d == nullptr) return;
        v = jlimit (d->min, d->max, v);
        if (auto* prm = p.apvts.getParameter (n.pid))
            prm->setValueNotifyingHost (n.fx != nullptr ? fxToNorm (*n.fx, v) : prm->convertTo0to1 (v));
    }

    void addEqBandAt (Point<float> pos)
    {
        const auto v = graphArea();
        const float f = 20.0f * std::pow (10.0f, 3.0f * jlimit (0.0f, 1.0f, (pos.x - v.getX()) / v.getWidth()));
        const float mix = std::max (0.05f, get (eqParamId (eqPre, -1, "mix").toRawUTF8()));
        const float db = (float) ((v.getCentreY() - pos.y) / (v.getHeight() * 0.5f) * graphRange) / mix;
        const int made = p.addEqBand (eqPre, f, jlimit (-36.0f, 36.0f, std::round (db * 2.0f) / 2.0f));
        if (made < 0) { AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "VOCALIZER", tr ("eqFull", lang)); return; }
        selBand = made;
        rebuildEq();
    }

    void eqMenu (int band, Point<float> pos)
    {
        PopupMenu m;
        if (band >= 0)
        {
            const auto b = eqBandAt (band);
            static const char* names[] = { "Bell", "Low shelf", "High shelf", "Low cut", "High cut" };
            for (int t = 0; t < NumEqTypes; ++t) m.addItem (10 + t, names[t], true, b.type == t);
            m.addSeparator();
            m.addItem (2, tr ("dynamic", lang), dsp::ParamEq::hasGain (b.type), b.dyn);
            m.addSeparator();
            m.addItem (1, tr ("removeBand", lang));
        }
        else m.addItem (3, tr ("addBand", lang), eqCount() < maxEqBands);
        Component::SafePointer<DetailPanel> safe (this);
        const char* pre = eqPre;
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (Rectangle<int> ((int) pos.x, (int) pos.y, 1, 1))),
                         [safe, band, pos, pre] (int r)
        {
            if (safe == nullptr || r == 0 || safe->eqPre != pre) return;
            auto& pr = safe->p;
            if (r == 1) { pr.removeEqBand (pre, band); safe->selBand = std::max (0, band - 1); safe->rebuildEq(); }
            else if (r == 2) pr.setParam (eqParamId (pre, band, "dyn"), safe->eqBandAt (band).dyn ? 0.0f : 1.0f);
            else if (r == 3) safe->addEqBandAt (pos);
            else if (r >= 10) pr.setParam (eqParamId (pre, band, "type"), (float) (r - 10));
            safe->repaint();
        });
    }

    void anchor (const MouseEvent& e)
    {
        altMode = e.mods.isAltDown();
        anchorPos = e.position;
        if (dragNodeData.x.valid()) anchorX = npGet (dragNodeData.x);
        if (dragNodeData.y.valid()) anchorY = npGet (dragNodeData.y);
        if (dragNodeData.q.valid()) anchorQ = npGet (dragNodeData.q);
    }

    int hitNode (Point<float> pos) const
    {
        int best = -1; float bestD = 15.0f;
        for (size_t i = 0; i < nodes.size(); ++i)
        {
            const float d = pos.getDistanceFrom ({ nodes[i].px, nodes[i].py });
            if (d < bestD) { bestD = d; best = (int) i; }
        }
        return best;
    }
    Rectangle<float> graphArea() const { return visual.reduced (0, 6); }
    float range() const { return dragNode >= 0 ? dragRange : graphRange; }
    float xOfF (double f) const { auto v = graphArea(); return v.getX() + (float) (std::log10 (f / 20.0) / 3.0) * v.getWidth(); }
    float yOfDb (double db) const { auto v = graphArea(); return v.getCentreY() - (float) (db / range()) * v.getHeight() * 0.5f; }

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

    // the dB scale of the graph grows with the EQ (no limit on boost/cut); frozen while dragging
    template <typename Mag>
    void updateRange (Mag mag, std::initializer_list<float> gains)
    {
        if (dragNode >= 0) return;
        double need = 0;   // boosts of the curve + every band gain (cut slopes of low/high cut don't count)
        for (double f = 25.0; f < 20000.0; f *= 1.12) need = std::max (need, mag (f));
        for (float gdb : gains) need = std::max (need, (double) std::abs (gdb));
        graphRange = need <= 15.0 ? 18.0f : (float) std::min (42.0, std::ceil ((need + 3.0) / 6.0) * 6.0);
    }

    void drawGrid (Graphics& g)
    {
        const auto v = graphArea();
        g.setColour (col::borderDim);
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
            g.drawVerticalLine ((int) xOfF (f), v.getY(), v.getBottom());
        const float half = range() * 0.5f;
        for (float db : { half, -half })
            g.drawHorizontalLine ((int) yOfDb (db), v.getX(), v.getRight());
        g.setColour (col::border);
        g.drawHorizontalLine ((int) yOfDb (0), v.getX(), v.getRight());
        g.setColour (col::muted.withAlpha (0.8f)); g.setFont (mono (9.5f));
        for (float db : { half, -half })
            g.drawText ((db > 0 ? "+" : u8 ("\xe2\x88\x92")) + String (roundToInt (std::abs (db))), Rectangle<float> (v.getRight() - 34, yOfDb (db) - 12, 30, 11), Justification::centredRight);
    }

    void drawFreqLabels (Graphics& g, bool qHint)
    {
        const auto v = graphArea();
        g.setColour (col::muted); g.setFont (mono (10.0f));
        const double labelHz[] = { 100.0, 1000.0, 10000.0 };
        const char* labelTxt[] = { "100", "1k", "10k" };
        for (int i = 0; i < 3; ++i)
            g.drawText (labelTxt[i], Rectangle<float> (xOfF (labelHz[i]) - 20, v.getBottom() - 14, 40, 12), Justification::centred);
        if (qHint)
        {
            g.setFont (sans (10.5f)); g.setColour (col::muted.withAlpha (0.8f));
            g.drawText (tr ("qHint", lang), Rectangle<float> (v.getX() + 8, v.getBottom() - 15, 220, 12), Justification::centredLeft);
        }
    }

    // curve + fill + draggable numbered points (+ readout of the point being dragged / hovered)
    template <typename Mag>
    void drawCurveAndNodes (Graphics& g, Mag mag, bool on, const std::vector<NodeData>& pts)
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

        for (auto nd : pts)
        {
            const double f = nd.x.valid() ? (double) npGet (nd.x) : 10000.0;
            nd.px = jlimit (v.getX() + 9, v.getRight() - 9, xOfF (f));
            nd.py = jlimit (v.getY() + 9, v.getBottom() - 9, yOfDb (on ? mag (f) : 0.0));
            const int idx = (int) nodes.size();
            const bool active = dragNode == idx;
            g.setColour (active ? col::accent : col::bg); g.fillEllipse (nd.px - 10, nd.py - 10, 20, 20);
            g.setColour (hoverNode == idx ? col::accentLt : col::accent); g.drawEllipse (nd.px - 10, nd.py - 10, 20, 20, 2.0f);
            g.setColour (col::text); g.setFont (mono (10.0f));
            g.drawText (nd.label, Rectangle<float> (nd.px - 10, nd.py - 10, 20, 20), Justification::centred);
            nodes.push_back (nd);
        }

        {
            String pos;
            for (auto& n : nodes) pos << n.px << " " << n.py << ";";
            getProperties().set ("nodes", pos);
        }
        const int show = dragNode >= 0 ? dragNode : hoverNode;
        if (show >= 0 && show < (int) nodes.size())
        {
            const auto& nd = nodes[(size_t) show];
            String t;
            if (nd.x.valid()) t << paramTextFor (nd.x);
            if (nd.y.valid()) t << (t.isEmpty() ? "" : "  ") << paramTextFor (nd.y);
            if (nd.q.valid()) t << (t.isEmpty() ? "" : "  ") << paramTextFor (nd.q);
            g.setFont (mono (10.5f));
            const float tw = GlyphArrangement::getStringWidth (mono (10.5f), t) + 14;
            const float x = jlimit (v.getX() + 2, v.getRight() - tw - 2, nd.px - tw * 0.5f);
            const float y = nd.py > v.getCentreY() ? nd.py - 36 : nd.py + 16;
            g.setColour (col::bg.withAlpha (0.92f)); g.fillRoundedRectangle (x, y, tw, 18, 4);
            g.setColour (col::accentLt); g.drawRoundedRectangle (x, y, tw, 18, 4, 1.0f);
            g.drawText (t, Rectangle<float> (x, y, tw, 18), Justification::centred);
        }
    }

    String paramTextFor (const NodeParam& n) const { return paramText (p, n.pid); }

    // spectrum (before grey, after purple, change orange/blue) - shared by the core EQ and extra EQs
    void drawSpectrum (Graphics& g, bool on)
    {
        const auto v = graphArea();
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
    }

    template <typename Mag>
    void drawExtremes (Graphics& g, Mag mag, double minFreqForCut)
    {
        const auto v = graphArea();
        double minDb = 0, maxDb = 0, minF = 0, maxF = 0;
        for (double f = 30.0; f <= 16000.0; f *= 1.02)
        {
            const double m = mag (f);
            if (f > minFreqForCut && m < minDb) { minDb = m; minF = f; }
            if (m > maxDb) { maxDb = m; maxF = f; }
        }
        auto tag = [&] (double f, double db, Colour c)
        {
            const String t = (db > 0 ? "+" : String::fromUTF8 ("\xe2\x88\x92")) + String (std::abs (db), 1) + " dB @ "
                           + (f >= 1000.0 ? String (f / 1000.0, 1) + "k" : String (roundToInt (f))) + " Hz";
            g.setFont (mono (10.5f));
            const float tw = GlyphArrangement::getStringWidth (mono (10.5f), t) + 12;
            const float x = jlimit (v.getX() + 2, v.getRight() - tw - 2, xOfF (f) - tw * 0.5f);
            // keep the tag clear of the point sitting on the peak
            const float py = yOfDb (db);
            const float y = db < 0 ? std::min (v.getBottom() - 38, py - 32) : std::max (v.getY() + 6, py + 16);
            g.setColour (col::bg.withAlpha (0.85f)); g.fillRoundedRectangle (x, y, tw, 16, 4);
            g.setColour (c); g.drawRoundedRectangle (x, y, tw, 16, 4, 1.0f);
            g.drawText (t, Rectangle<float> (x, y, tw, 16), Justification::centred);
        };
        if (minDb < -0.5) tag (minF, minDb, cutColour);
        if (maxDb > 0.5)  tag (maxF, maxDb, boostColour);
    }

    dsp::Settings eqSettings() const
    {
        dsp::Settings s;
        s.rvLowcut = get ("rv_lowcut"); s.rvLowcutQ = get ("rv_lowcut_q"); s.rvHighcut = get ("rv_highcut"); s.rvHighcutQ = get ("rv_highcut_q");
        s.rvMid = get ("rv_mid"); s.rvMidFreq = get ("rv_mid_freq"); s.rvMidQ = get ("rv_mid_q");
        return s;
    }

    dsp::EqBand eqBandAt (int k) const
    {
        auto f = [&] (const char* field) { return get (eqParamId (eqPre, k, field).toRawUTF8()); };
        dsp::EqBand b;
        b.type = roundToInt (f ("type")); b.freq = f ("freq"); b.gain = f ("gain"); b.q = f ("q");
        b.dyn = f ("dyn") > 0.5f; b.range = f ("range"); b.thr = f ("thr");
        return b;
    }

    // --- corrective EQ / Tone EQ: spectrum + curve + up to 8 points; dynamic bands show how far
    //     they may go (bracket = Range) and where they are right now (dot + number) ---
    void drawParamEq (Graphics& g)
    {
        const double sr = 48000.0;
        const bool on = get (module == EQ ? "eq_on" : "te_on") > 0.5f;
        const int nb = eqCount();
        const float mix = get (eqParamId (eqPre, -1, "mix").toRawUTF8());
        auto& peq = module == EQ ? p.chain.corrEq : p.chain.toneEq;
        dsp::Biquad fs[maxEqBands][2], fl[maxEqBands][2];
        bool two[maxEqBands] {}, twoL[maxEqBands] {};
        dsp::EqBand bands[maxEqBands];
        bool anyDyn = false;
        float gains[maxEqBands] {};
        for (int k = 0; k < nb; ++k)
        {
            bands[k] = eqBandAt (k);
            const float d = bands[k].dyn ? peq.dynDb[k].load() : 0.0f;
            anyDyn = anyDyn || std::abs (d) > 0.05f;
            dsp::ParamEq::bandFilters (sr, bands[k], bands[k].gain * mix, fs[k][0], fs[k][1], two[k]);
            dsp::ParamEq::bandFilters (sr, bands[k], (bands[k].gain + d) * mix, fl[k][0], fl[k][1], twoL[k]);
            gains[k] = dsp::ParamEq::hasGain (bands[k].type) ? bands[k].gain * mix : 0.0f;
        }
        auto magStatic = [&] (double f)
        {
            double m = 0;
            for (int k = 0; k < nb; ++k) { m += dsp::magDb (fs[k][0], f, sr); if (two[k]) m += dsp::magDb (fs[k][1], f, sr); }
            return m;
        };
        auto magLive = [&] (double f)
        {
            double m = 0;
            for (int k = 0; k < nb; ++k) { m += dsp::magDb (fl[k][0], f, sr); if (twoL[k]) m += dsp::magDb (fl[k][1], f, sr); }
            return m;
        };
        updateRange (magStatic, { gains[0], gains[1], gains[2], gains[3], gains[4], gains[5], gains[6], gains[7] });
        drawGrid (g);
        drawSpectrum (g, on);
        std::vector<NodeData> pts;
        for (int k = 0; k < nb; ++k)
        {
            const bool gainT = dsp::ParamEq::hasGain (bands[k].type);
            pts.push_back ({ 0, 0, core (eqParamId (eqPre, k, "freq")), gainT ? core (eqParamId (eqPre, k, "gain")) : NodeParam {},
                             core (eqParamId (eqPre, k, "q")), gainT ? mix : 0.0f, String (k + 1) });
        }
        drawCurveAndNodes (g, magStatic, on, pts);
        const auto v = graphArea();
        if (on && anyDyn)   // the curve as it is right now (dynamic bands moved)
        {
            Path live; bool first = true;
            for (float x = v.getX(); x <= v.getRight(); x += 2.0f)
            {
                const double f = 20.0 * std::pow (10.0, 3.0 * (x - v.getX()) / v.getWidth());
                const float y = jlimit (v.getY(), v.getBottom(), yOfDb (magLive (f)));
                if (first) { live.startNewSubPath (x, y); first = false; } else live.lineTo (x, y);
            }
            g.setColour (col::amber.withAlpha (0.8f));
            g.strokePath (live, PathStrokeType (1.4f));
        }
        for (int k = 0; k < nb && k < (int) nodes.size(); ++k)
        {
            const auto& nd = nodes[(size_t) k];
            if (k == selBand)
            {
                g.setColour (col::accentLt);
                g.drawEllipse (nd.px - 14, nd.py - 14, 28, 28, 1.2f);
            }
            if (! (bands[k].dyn && dsp::ParamEq::hasGain (bands[k].type))) continue;
            // bracket from the static gain to static + Range, and the live position
            const float y0 = nd.py, y1 = jlimit (v.getY() + 2, v.getBottom() - 2, yOfDb (magStatic (bands[k].freq) + bands[k].range * mix));
            const float d = peq.dynDb[k].load();
            const float yl = jlimit (v.getY() + 2, v.getBottom() - 2, yOfDb (magStatic (bands[k].freq) + d * mix));
            const float bx = nd.px + 15;
            g.setColour (col::amber.withAlpha (0.55f));
            g.drawLine (bx, y0, bx, y1, 1.5f);
            g.drawLine (bx - 4, y1, bx + 4, y1, 1.5f);
            g.setColour (col::amber);
            g.fillEllipse (bx - 3.5f, yl - 3.5f, 7, 7);
            g.setFont (mono (10.0f));
            g.drawText ("D", Rectangle<float> (nd.px - 6, nd.py - 26, 12, 11), Justification::centred);
            if (std::abs (d) > 0.05f)
                g.drawText ((d > 0 ? "+" : u8 ("\xe2\x88\x92")) + String (std::abs (d), 1), Rectangle<float> (bx + 6, yl - 7, 44, 14), Justification::centredLeft);
        }
        if (on && nb > 0) drawExtremes (g, magStatic, 40.0);
        drawFreqLabels (g, true);
    }

    // --- extra EQ: same picture, its own five points ---
    void drawFxEq (Graphics& g)
    {
        const double sr = 48000.0;
        const bool on = p.apvts.getRawParameterValue (slotOnId (slot))->load() > 0.5f;
        float v[slotParams] {};
        for (int j = 0; j < (int) fxSpec (FxEQ).params.size(); ++j) v[j] = p.getSlotValue (slot, j);
        dsp::Biquad f[6];
        dsp::FxUnit::eqFilters (sr, v, f);
        const bool lc = v[0] > 20.5f, hc = v[10] < 19900.0f;
        auto mag = [&] (double fr)
        {
            double m = magOf ({ &f[1], &f[2], &f[3] }, fr, sr);
            if (lc) m += magOf ({ &f[0] }, fr, sr);
            if (hc) m += magOf ({ &f[4] }, fr, sr);
            return m;
        };
        updateRange (mag, { v[2] * v[11], v[5] * v[11], v[8] * v[11] });
        drawGrid (g);
        drawSpectrum (g, on);
        const float mix = v[11];
        drawCurveAndNodes (g, mag, on, {
            { 0, 0, fxp (0), {}, {}, 0.0f, "L" },
            { 0, 0, fxp (1), fxp (2), fxp (3), mix, "1" },
            { 0, 0, fxp (4), fxp (5), fxp (6), mix, "2" },
            { 0, 0, fxp (7), fxp (8), fxp (9), mix, "3" },
            { 0, 0, fxp (10), {}, {}, 0.0f, "H" } });
        if (on) drawExtremes (g, mag, lc ? (double) v[0] * 1.6 : 30.0);
        drawFreqLabels (g, true);
    }

    // --- core reverb: the reverb's EQ with draggable points (low cut, mid, high cut) ---
    void drawReverbEq (Graphics& g)
    {
        const double sr = 48000.0;
        const bool on = get ("rv_on") > 0.5f;
        const auto s = eqSettings();
        dsp::Biquad lc, hc, mid;
        dsp::Chain::reverbEqFilters (sr, s, lc, hc, mid);
        auto mag = [&] (double f) { return magOf ({ &lc, &hc, &mid }, f, sr); };
        updateRange (mag, { s.rvMid });
        drawGrid (g);
        drawCurveAndNodes (g, mag, on, {
            { 0, 0, core ("rv_lowcut"), {}, core ("rv_lowcut_q"), 0.0f, "L" },
            { 0, 0, core ("rv_mid_freq"), core ("rv_mid"), core ("rv_mid_q"), 1.0f, "M" },
            { 0, 0, core ("rv_highcut"), {}, core ("rv_highcut_q"), 0.0f, "H" } });
        g.setFont (sans (11.5f)); g.setColour (col::muted);
        g.drawText (tr ("reverbEq", lang), graphArea().reduced (10, 6).withHeight (16), Justification::topLeft);
        drawFreqLabels (g, true);
    }

    void drawFxReverb (Graphics& g)
    {
        const double sr = 48000.0;
        const bool on = p.apvts.getRawParameterValue (slotOnId (slot))->load() > 0.5f;
        dsp::Biquad lc, hc;
        lc.highpass (sr, p.getSlotValue (slot, 4), 0.7071);
        hc.lowpass (sr, p.getSlotValue (slot, 5), 0.7071);
        auto mag = [&] (double f) { return magOf ({ &lc, &hc }, f, sr); };
        updateRange (mag, {});
        drawGrid (g);
        drawCurveAndNodes (g, mag, on, {
            { 0, 0, fxp (4), {}, {}, 0.0f, "L" },
            { 0, 0, fxp (5), {}, {}, 0.0f, "H" } });
        g.setFont (sans (11.5f)); g.setColour (col::muted);
        g.drawText (tr ("reverbEq", lang), graphArea().reduced (10, 6).withHeight (16), Justification::topLeft);
        drawFreqLabels (g, false);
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

    // --- Other modules / extra effects: one big main knob (+ gain reduction for dynamics) ---
    void drawPlain (Graphics& g)
    {
        if (! bigKnob) return;
        auto kb = bigKnob->getBounds().toFloat();
        const float x = kb.getRight() + 32;
        g.setFont (sans (22.0f, true)); g.setColour (col::text);
        g.drawText (paramLabel (*bigDef, lang), Rectangle<float> (x, kb.getY() + 22, 300, 28), Justification::centredLeft);
        g.setFont (mono (16.0f)); g.setColour (col::accentLt);
        g.drawText (paramText (p, bigId), Rectangle<float> (x, kb.getY() + 52, 300, 22), Justification::centredLeft);
        g.setFont (sans (13.0f)); g.setColour (col::muted);
        g.drawText (tr ("mainControl", lang), Rectangle<float> (x, kb.getY() + 80, 360, 20), Justification::centredLeft);

        const bool showGr = module == Comp || module == DeEss || fxType == FxComp || fxType == FxDeEss || fxType == FxGate;
        if (showGr)
        {
            const float gr = slot >= 0 ? p.chain.fx[slot].gr.load() : module == Comp ? p.chain.compGr.load() : p.chain.deessGr.load();
            grSmooth = std::max (gr, grSmooth * 0.92f);
            const float full = fxType == FxGate ? 40.0f : 12.0f;
            auto bar = Rectangle<float> (x, kb.getY() + 108, 220, 6);
            g.setColour (col::borderDim); g.fillRoundedRectangle (bar, 3);
            g.setColour (col::amber); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * jlimit (0.0f, 1.0f, grSmooth / full)), 3);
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

        if (! linked) { pillRects = {}; closeRects = {}; colRects = {}; xoX = {}; }
        if (! linked)
        {
            g.setFont (sans (15.0f, true)); g.setColour (col::text);
            g.drawText (tr ("noLink", lang), v.withHeight (24), Justification::centredLeft);
            drawParagraph (g, tr ("fitHowTo", lang), v.withTrimmedTop (32).withWidth (std::min (v.getWidth(), 560.0f)), sans (13.0f), col::muted);
            drawParagraph (g, tr ("linkInProcess", lang), v.withTrimmedTop (90).withWidth (std::min (v.getWidth(), 560.0f)), sans (12.0f), col::muted);
            return;
        }

        // auto-tune state
        {
            const auto st = p.getFitTuneState();
            String btn = tr ("fitAuto", lang);
            if (st == VocalizerProcessor::FitTune::Listening)
                btn = tr ("fitListening", lang) + u8 ("\xe2\x80\xa6 ") + String (roundToInt (p.getFitTuneProgress() * 100.0f)) + " %";
            if (fitAutoBtn.getButtonText() != btn) fitAutoBtn.setButtonText (btn);
        }

        // bands on a log frequency axis; every band spans from one crossover to the next
        const int nb = p.getFitBandCount();
        fitArea = Rectangle<float> (v.getX(), v.getY() + 60, v.getWidth(), v.getHeight() - 78);
        fitScale = 12.0f;
        auto xOf = [&] (float f) { return fitArea.getX() + fitArea.getWidth() * std::log10 (jlimit (20.0f, 20000.0f, f) / 20.0f) / 3.0f; };
        auto hz = [] (float f) { return f >= 995.f ? String (f / 1000.f, f >= 9950.f ? 0 : 1) + "k" : String (roundToInt (f)); };

        g.setFont (sans (12.0f)); g.setColour (beatAlive ? col::green : col::muted);
        g.drawText ((beatAlive ? tr ("fitReceiving", lang) + ": " : tr ("fitNoSignal", lang) + ": ") + p.getLinkTargetName(),
                    v.withHeight (18), Justification::centredLeft);
        {
            const auto st = p.getFitTuneState();
            String sub = st == VocalizerProcessor::FitTune::Listening ? tr ("fitWaitPlay", lang)
                       : nb == 1 ? tr ("wholeBeat", lang)
                       : p.isFitTuned() ? u8 ("\xe2\x9c\x93 ") + tr ("fitTuned", lang) : tr ("fitDragHint", lang);
            g.setFont (sans (11.5f)); g.setColour (st == VocalizerProcessor::FitTune::Listening ? col::amber : col::muted);
            g.drawText (sub, v.withTrimmedTop (20).withHeight (16), Justification::centredLeft);
        }

        float total = 0;
        pillRects = {}; closeRects = {}; colRects = {}; muteRects = {}; soloRects = {};
        for (int b = 0; b < nb; ++b)
        {
            const float lo = p.getFitEdge (b), hi = p.getFitEdge (b + 1);
            const bool on = get (fitBandParamId (b).toRawUTF8()) > 0.5f;
            const float lim = get (fitLimitParamId (b).toRawUTF8());
            auto colR = Rectangle<float> (xOf (lo) + 2, fitArea.getY(), xOf (hi) - xOf (lo) - 4, fitArea.getHeight());
            colRects[(size_t) b] = colR;
            g.setColour (on ? col::panel : col::bg.brighter (0.015f));
            g.fillRoundedRectangle (colR, 4);
            g.setColour (on ? col::border : col::borderDim);
            g.drawRoundedRectangle (colR, 4, 1.0f);

            // on/off pill + remove (x) above the band
            const float cx = colR.getCentreX();
            const bool narrow = colR.getWidth() < 64;
            auto pill = Rectangle<float> (cx - 18 - (nb > 1 && ! narrow ? 10 : 0), colR.getY() - 20, 36, 15);
            pillRects[(size_t) b] = pill.expanded (2);
            g.setColour (on ? col::accent : col::bg);
            g.fillRoundedRectangle (pill, 7.5f);
            g.setColour (on ? col::accent : col::border);
            g.drawRoundedRectangle (pill, 7.5f, 1.0f);
            g.setFont (sans (9.5f, true)); g.setColour (on ? col::text : col::muted);
            g.drawText (on ? String ("ON") : tr ("bandOff", lang), pill, Justification::centred);
            if (nb > 1)
            {
                auto x = narrow ? Rectangle<float> (cx - 7, colR.getY() + 4, 14, 14) : Rectangle<float> (pill.getRight() + 5, pill.getY(), 15, 15);
                closeRects[(size_t) b] = x.expanded (2);
                g.setColour (col::muted);
                g.drawLine (x.getX() + 4, x.getY() + 4, x.getRight() - 4, x.getBottom() - 4, 1.4f);
                g.drawLine (x.getRight() - 4, x.getY() + 4, x.getX() + 4, x.getBottom() - 4, 1.4f);
            }

            // M / S: listen to the beat band by band (mute it, or hear only the soloed ones)
            {
                const bool m = (p.fitMuteMask.load() >> b) & 1, so = (p.fitSoloMask.load() >> b) & 1;
                const float bw = 18, by = colR.getBottom() - 50;
                auto mr = Rectangle<float> (colR.getRight() - 2 * bw - 6, by, bw, 15), sr2 = mr.translated (bw + 2, 0);
                if (colR.getWidth() < 46) { mr = Rectangle<float> (cx - bw / 2, by - 17, bw, 15); sr2 = mr.translated (0, 17); }
                muteRects[(size_t) b] = mr; soloRects[(size_t) b] = sr2;
                for (int i = 0; i < 2; ++i)
                {
                    const auto r2 = i == 0 ? mr : sr2;
                    const bool act = i == 0 ? m : so;
                    const Colour c = i == 0 ? col::amber : col::green;
                    g.setColour (act ? c : col::bg); g.fillRoundedRectangle (r2, 3);
                    g.setColour (act ? c : col::border); g.drawRoundedRectangle (r2, 3, 1.0f);
                    g.setFont (sans (9.5f, true)); g.setColour (act ? col::bg : col::muted);
                    g.drawText (i == 0 ? "M" : "S", r2, Justification::centred);
                }
            }

            // vocal activity (bottom-up, purple, thin)
            const float act = on ? jlimit (0.0f, 1.0f, (p.chain.fitULvlDb[(size_t) b].load() + 70.0f) / 60.0f) : 0.0f;
            g.setColour (col::accent.withAlpha (0.4f));
            g.fillRoundedRectangle (colR.withTrimmedTop (colR.getHeight() * (1.0f - act)).withTrimmedLeft (colR.getWidth() * 0.72f).reduced (2, 0), 2);

            // GR (top-down, orange) under the Limit handle
            const float red = ! on || ! beatAlive ? 0.0f : sl->reductionDb[(size_t) b].load();
            redSmooth[b] += 0.35f * (red - redSmooth[b]);
            total = std::max (total, redSmooth[b]);
            const float grW = colR.getWidth() * (colR.getWidth() > 50 ? 0.62f : 0.7f);
            g.setColour (cutColour.withAlpha (on ? 0.85f : 0.3f));
            g.fillRoundedRectangle (Rectangle<float> (colR.getX() + 3, colR.getY() + 2, grW - 6, (colR.getHeight() - 4) * jlimit (0.0f, 1.0f, redSmooth[b] / fitScale)), 2);
            // Limit: a handle line you drag up/down
            const float ly = colR.getY() + colR.getHeight() * jlimit (0.0f, 1.0f, lim / fitScale);
            g.setColour (on ? cutColour : cutColour.withAlpha (0.35f));
            g.drawLine (colR.getX() + 3, ly, colR.getRight() - 3, ly, fitDrag == 2 && fitDragIndex == b ? 2.5f : 1.6f);
            g.fillRoundedRectangle (cx - 10, ly - 3, 20, 6, 3);

            g.setFont (mono (10.0f)); g.setColour (on ? col::text : col::muted);
            const auto txt = Rectangle<float> (colR.getX() - 6, colR.getBottom() - 30, colR.getWidth() + 12, 12);
            g.drawText (redSmooth[b] > 0.05f ? String::fromUTF8 ("\xe2\x88\x92") + String (redSmooth[b], 1) : String ("0.0"), txt, Justification::centred);
            g.setColour (cutColour.withAlpha (on ? 0.9f : 0.4f));
            g.drawText ((colR.getWidth() > 54 ? tr ("limit", lang) + " " : String()) + String (lim, 1), txt.translated (0, 13), Justification::centred);
            g.setColour (col::muted);
            g.drawFittedText (nb == 1 ? String ("20 Hz - 20 kHz") : hz (lo) + "-" + hz (hi),
                              Rectangle<int> ((int) colR.getX() - 4, (int) colR.getBottom() + 3, (int) colR.getWidth() + 8, 12), Justification::centred, 1, 0.7f);
        }
        // crossover handles
        xoX = {};
        for (int i = 0; i + 1 < nb; ++i)
        {
            const float x = xOf (p.getFitEdge (i + 1));
            xoX[(size_t) i] = x;
            const bool act = fitDrag == 1 && fitDragIndex == i;
            g.setColour (act ? col::accentLt : col::accent.withAlpha (0.7f));
            g.fillRoundedRectangle (x - (act ? 2.0f : 1.5f), fitArea.getY() - 2, act ? 4.0f : 3.0f, fitArea.getHeight() + 4, 1.5f);
            g.fillRoundedRectangle (x - 4, fitArea.getCentreY() - 10, 8, 20, 3);
            if (act)
            {
                g.setFont (mono (10.5f)); g.setColour (col::accentLt);
                g.drawText (hz (p.getFitEdge (i + 1)) + " Hz", Rectangle<float> (x - 40, fitArea.getY() - 36, 80, 14), Justification::centred);
            }
        }
        {   // positions for the test harness (drives the graph like a mouse)
            String t;
            for (int b = 0; b < nb; ++b) t << colRects[(size_t) b].getCentreX() << " " << colRects[(size_t) b].getY() << " " << colRects[(size_t) b].getHeight()
                                           << " " << closeRects[(size_t) b].getCentreX() << " " << closeRects[(size_t) b].getCentreY()
                                           << " " << soloRects[(size_t) b].getCentreX() << " " << soloRects[(size_t) b].getCentreY() << ";";
            getProperties().set ("fitCols", t);
            String xs;
            for (int i = 0; i + 1 < nb; ++i) xs << xoX[(size_t) i] << ";";
            getProperties().set ("fitXo", xs);
        }
        // legend + total GR
        g.setFont (sans (11.5f));
        const float ly = v.getY();
        float lx = v.getCentreX() - 190;
        g.setColour (cutColour); g.fillRect (lx, ly + 5, 12.0f, 8.0f);
        g.setColour (col::muted); g.drawText ("GR " + tr ("beatDucked", lang), Rectangle<float> (lx + 18, ly, 150, 18), Justification::centredLeft);
        lx += 160;
        g.setColour (col::accent.withAlpha (0.7f)); g.fillRect (lx, ly + 5, 12.0f, 8.0f);
        g.setColour (col::muted); g.drawText (tr ("vocalBands", lang), Rectangle<float> (lx + 18, ly, 90, 18), Justification::centredLeft);
        g.setFont (mono (11.0f)); g.setColour (total > 0.05f ? cutColour : col::muted);
        g.drawText ("GR max " + String::fromUTF8 ("\xe2\x88\x92") + String (total, 1) + " dB", Rectangle<float> (v.getCentreX() - 190, ly + 18, 200, 16), Justification::centredLeft);
    }

    float fitFreqAt (float x) const
    {
        return 20.0f * std::pow (10.0f, 3.0f * jlimit (0.0f, 1.0f, (x - fitArea.getX()) / fitArea.getWidth()));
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
    int item = EQ, module = -1, slot = -1, fxType = FxNone, slowTick = 0;
    int dragNode = -1, hoverNode = -1;
    NodeData dragNodeData;
    bool altMode = false;
    Point<float> anchorPos;
    float anchorX = 0, anchorY = 0, anchorQ = 1, graphRange = 18.0f, dragRange = 18.0f, colW = 120.0f;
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
    std::vector<String> shownIds;
    std::vector<std::unique_ptr<Slider>> sliders;
    std::vector<std::unique_ptr<SliderAtt>> atts;
    std::unique_ptr<Slider> bigKnob;
    std::unique_ptr<SliderAtt> bigAtt;
    const ParamDef* bigDef = nullptr;
    String bigId;
    std::vector<NodeData> nodes;
    float inSmooth = 0, gateSmooth = 1, grSmooth = 0, redSmooth[link::maxFit] {};
    std::array<Rectangle<float>, link::maxFit> pillRects {}, closeRects {}, colRects {};
    std::array<float, link::maxFit - 1> xoX {};
    Rectangle<float> fitArea;
    float fitScale = 12.0f;
    int fitDrag = 0, fitDragIndex = -1;   // 1 = crossover, 2 = limit
    TextButton fitAutoBtn, addBandBtn;
    // parametric EQ band editor
    const char* eqPre = nullptr;
    int selBand = 0;
    bool advRequested = false;
    ComboBox typeBox;
    TextButton dynBtn, removeBandBtn;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> typeAtt;
    std::unique_ptr<ButtonAtt> dynAtt;
    std::array<Rectangle<float>, link::maxFit> muteRects {}, soloRects {};
    int eqCount() const { return eqPre ? jlimit (0, maxEqBands, roundToInt (p.apvts.getRawParameterValue (eqParamId (eqPre, -1, "n"))->load())) : 0; }
    void rebuildEq() { rebuild (item, advRequested, lang); }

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

        for (int i = 0; i < numPresets; ++i) preset.addItem (u8 (presetInfo (i).en), i + 1);
        presetAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id::preset, preset);
        preset.onChange = [this] { repaint(); };
        addAndMakeVisible (preset);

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
        preset.setVisible (! help);
        preset.setTooltip (tr ("presetTip", lang));
        for (int i = 0; i < numPresets; ++i)
            preset.changeItemText (i + 1, u8 (lang == Lang::CZ ? presetInfo (i).cz : presetInfo (i).en));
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
            const bool extra = module >= slotItemBase;
            const int helpModule = extra ? fxSpec (p.getSlotType (module - slotItemBase)).helpModule : module;
            const auto& t = moduleText (jlimit (0, NumModules - 1, helpModule), lang);
            g.setFont (sans (13.0f, true)); g.setColour (col::accentLt);
            g.drawText (tr ("help", lang) + u8 (" \xc2\xb7 ") + itemName (p, module, lang), 18, 18, (int) w - 70, 24, Justification::centredLeft);
            float y = 58;
            g.setFont (sans (12.5f, true)); g.setColour (col::text);
            g.drawText (tr ("whatItDoes", lang), 18, (int) y, (int) w - 36, 18, Justification::centredLeft);
            y += 22;
            const bool gate = extra && p.getSlotType (module - slotItemBase) == FxGate;
            y += drawParagraph (g, gate ? tr ("gateWhat", lang) : u8 (t.what), { 18, y, w - 36, 200 }, sans (13.0f), col::helpText) + 18;
            g.setFont (sans (12.5f, true)); g.setColour (col::text);
            g.drawText (tr ("whenToTouch", lang), 18, (int) y, (int) w - 36, 18, Justification::centredLeft);
            y += 22;
            y += drawParagraph (g, gate ? tr ("gateTip", lang) : u8 (t.tip), { 18, y, w - 36, 200 }, sans (13.0f), col::helpText) + 14;
            if (extra) drawParagraph (g, tr ("extraHelp", lang), { 18, y, w - 36, 200 }, sans (12.0f), col::accentLt);
            drawParagraph (g, tr ("clickModule", lang), { 18, (float) getHeight() - 40, w - 36, 30 }, sans (12.0f), col::muted);
            return;
        }
        g.setFont (mono (11.0f)); g.setColour (col::muted);
        g.drawText (tr ("autoMix", lang), pad, 16, 200, 20, Justification::centredLeft);
        const float tx = (float) amount.getRight() + 16;
        g.setFont (sans (14.0f, true)); g.setColour (col::text);
        g.drawText (tr ("autoAmount", lang), (int) tx, 46, (int) (w - tx - pad), 20, Justification::centredLeft);
        drawParagraph (g, tr ("autoAmountDesc", lang), { tx, 68, w - tx - pad, 50 }, sans (12.0f), col::muted);
        g.setFont (mono (12.0f)); g.setColour (col::text);
        g.drawText (String (roundToInt (p.apvts.getRawParameterValue (id::autoAmount)->load() * 100)) + " %",
                    amount.getX(), amount.getBottom() + 2, amount.getWidth(), 16, Justification::centred);
        g.setFont (sans (12.0f)); g.setColour (col::muted);
        g.drawText (tr ("style", lang), pad, style.getY() - 20, 200, 18, Justification::centredLeft);
        g.drawText (tr ("preset", lang), pad, preset.getY() - 20, 200, 18, Justification::centredLeft);
        {
            const auto& pi = presetInfo (roundToInt (p.apvts.getRawParameterValue (id::preset)->load()));
            g.setFont (sans (11.5f)); g.setColour (col::accentLt.withAlpha (0.9f));
            g.drawFittedText (u8 (lang == Lang::CZ ? pi.goalCz : pi.goalEn), Rectangle<int> (pad, preset.getBottom() + 4, (int) w - 2 * pad, 44),
                              Justification::topLeft, 3, 1.0f);
            g.setFont (sans (12.0f)); g.setColour (col::muted);
        }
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
        amount.setBounds (pad, 40, 64, 64);
        preset.setBounds (pad, 150, inner, 30);
        style.setBounds (pad, 254, inner, 28);
        const int bw = (inner - 3 * 4) / 4;
        for (int i = 0; i < numCharacters; ++i)
            chars[(size_t) i].setBounds (pad + i * (bw + 4), 310, bw, 28);
        output.setBounds (pad, 364, inner, 24);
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
    ComboBox style, preset;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> styleAtt, presetAtt;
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
            { "eqFound", a.valid ? [&a] { int d = 0; for (int k = 0; k < a.eqCount; ++k) d += a.eqBand[k].dyn ? 1 : 0;
                                          return String (a.eqCount) + (d > 0 ? " (" + String (d) + " dyn.)" : String()); }() : dash },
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
        const int nb = idx >= 0 ? jlimit (1, link::maxFit, link::Registry::get().slot (idx).count.load()) : 1;
        const float bw = meters.getWidth() / (float) nb;
        for (int b = 0; b < nb; ++b)
        {
            const float red = idx >= 0 ? link::Registry::get().slot (idx).reductionDb[(size_t) b].load() : 0.0f;
            sm[b] += 0.3f * (red - sm[b]);
            auto c = Rectangle<float> (meters.getX() + b * bw + 10, meters.getY() + 14, bw - 20, meters.getHeight() - 44);
            g.setColour (col::panel); g.fillRoundedRectangle (c, 4);
            g.setColour (Colour (0xfffb923c).withAlpha (0.85f));
            g.fillRoundedRectangle (c.withHeight (c.getHeight() * jlimit (0.0f, 1.0f, sm[b] / 12.0f)), 4);
            g.setFont (mono (10.0f)); g.setColour (col::muted);
            auto hz = [] (float f) { return f >= 1000.f ? String (f / 1000.f, 1) + "k" : String (roundToInt (f)); };
            const float lo = b == 0 ? 20.0f : link::Registry::get().slot (idx).xover[(size_t) b - 1].load();
            const float hi = b == nb - 1 ? 20000.0f : link::Registry::get().slot (idx).xover[(size_t) b].load();
            g.drawText (nb == 1 ? String ("20-20k") : hz (lo) + "-" + hz (hi), Rectangle<float> (c.getX() - 6, c.getBottom() + 6, c.getWidth() + 12, 12), Justification::centred);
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
    float sm[link::maxFit] {};
};

// ------------------------------------------------------------------------------------------------
// Content: the whole 1200 x 760 window (scaled by the editor)
// ------------------------------------------------------------------------------------------------
class Content : public Component, private Timer, private ValueTree::Listener, private AsyncUpdater
{
public:
    explicit Content (VocalizerProcessor& proc) : p (proc), strip (proc, stripView), detail (proc), side (proc), page (proc), linkView (proc)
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

        detail.setComponentID ("detail");
        stripView.setViewedComponent (&strip, false);
        stripView.setScrollBarsShown (false, true, false, true);
        stripView.setScrollBarThickness (8);
        addAndMakeVisible (stripView);
        strip.onSelect = [this] (int sel) { setUi ("selected", sel); };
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

    ~Content() override { p.uiState.removeListener (this); cancelPendingUpdate(); }

    void paint (Graphics& g) override
    {
        g.fillAll (col::bg);
        g.setColour (col::header);
        g.fillRect (0, 0, getWidth(), 56);
        g.setColour (col::borderDim);
        g.drawHorizontalLine (55, 0, (float) getWidth());

        drawLogo (g, { 20, 15, 26, 26 });
        g.setFont (sans (17.0f, true)); g.setColour (col::text);
        g.drawText ("V O C A L I Z E R", 56, 8, 170, 24, Justification::centredLeft);
        g.setFont (sans (10.5f)); g.setColour (col::accentLt.withAlpha (0.85f));
        g.drawText ("by silenTone.", 57, 31, 120, 14, Justification::centredLeft);
       #ifdef VOCALIZER_VERSION
        g.setFont (mono (10.0f)); g.setColour (col::muted);
        g.drawText (String ("v") + VOCALIZER_VERSION, 186, 15, 60, 14, Justification::centredLeft);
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

        // one grid: 20 px margins, tiles in a scrollable row, 16 px between panels
        constexpr int margin = 20, tileY = 72, sideW = 290;
        const int rowW = getWidth() - 2 * margin;
        const int x0 = margin;
        stripView.setBounds (x0, tileY, rowW, TileStrip::tileH + 12);
        strip.rebuild();
        strip.scrollToItem ((int) p.uiState.getProperty ("selected", (int) EQ));
        const int panelY = stripView.getBottom() + 4, panelH = getHeight() - panelY - margin;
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
        if (prop.toString() == "orderChanged") { triggerAsyncUpdate(); return; }   // never rebuild tiles inside their own callbacks
        refresh();
    }

    void handleAsyncUpdate() override { refresh(); }

    void refresh()
    {
        const Lang lang = p.getLang();
        const bool adv = p.uiState.getProperty ("advanced", false);
        const bool help = p.uiState.getProperty ("help", false);
        int sel = (int) p.uiState.getProperty ("selected", (int) EQ);
        const bool validExtra = sel >= slotItemBase && sel < slotItemBase + numSlots && p.getSlotType (sel - slotItemBase) != FxNone;
        if (! validExtra && (sel < 0 || sel >= NumModules)) sel = EQ;
        if (const auto sig = strip.signature(); sig != stripSig) { stripSig = sig; strip.rebuild(); shownModule = -1; }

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

        strip.setLang (lang);
        strip.setHelp (help);
        strip.setSelected (sel);
        if (sel != shownModule) strip.scrollToItem (sel);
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
        stripView.setVisible (! linkMode);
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
                strip.repaintTiles();
                side.repaint();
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
        if (upd.notes.isNotEmpty()) body << "\n\n" << tr ("whatsNew", lang) << ":\n" << upd.notes;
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
                    if (ok && target.existsAsFile())
                    {
                        // an installer opens right away; a zip is shown in the Downloads folder
                        if (target.hasFileExtension ("pkg;exe")) { if (! target.startAsProcess()) target.revealToUser(); }
                        else target.revealToUser();
                    }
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
    Viewport stripView;
    TileStrip strip;
    String stripSig;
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
