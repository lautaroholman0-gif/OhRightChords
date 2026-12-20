#include "PluginEditor.h"
#include "BinaryData.h"

using namespace ohr;

//==============================================================================
static juce::Typeface::Ptr typeface (int which)
{
    static juce::Typeface::Ptr tf[4] = {
        juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceMonoRegular_ttf, (size_t) BinaryData::SpaceMonoRegular_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceMonoBold_ttf, (size_t) BinaryData::SpaceMonoBold_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::BigShouldersDisplayMedium_ttf, (size_t) BinaryData::BigShouldersDisplayMedium_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::BigShouldersDisplayThin_ttf, (size_t) BinaryData::BigShouldersDisplayThin_ttfSize),
    };
    return tf[juce::jlimit (0, 3, which)];
}

juce::Font monoFont (float h, bool bold) { return juce::Font (juce::FontOptions (typeface (bold ? 1 : 0)).withHeight (h)); }
juce::Font tallFont (float h, bool thin) { return juce::Font (juce::FontOptions (typeface (thin ? 3 : 2)).withHeight (h)); }

static float textWidth (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }

static void dottedRing (juce::Graphics& g, juce::Point<float> c, float r, int dots, float size, juce::Colour col)
{
    g.setColour (col);
    for (int k = 0; k < dots; ++k)
    {
        const auto p = c.getPointOnCircumference (r, juce::MathConstants<float>::twoPi * (float) k / (float) dots);
        g.fillEllipse (p.x - size * 0.5f, p.y - size * 0.5f, size, size);
    }
}

static juce::String spanishNote (int midi)
{
    static const char* n[12] = { "do", "do#", "re", "re#", "mi", "fa", "fa#", "sol", "sol#", "la", "la#", "si" };
    return juce::String (n[((midi % 12) + 12) % 12]) + juce::String (midi / 12 - 2);
}

static juce::String intervalName (int i)
{
    static const char* n[15] = { "1", "b2", "2", "b3", "3", "4", "b5", "5", "#5", "6", "b7", "7", "8", "b9", "9" };
    return i >= 0 && i < 15 ? n[i] : juce::String (i);
}

//==============================================================================
SchemLookAndFeel::SchemLookAndFeel()
{
    setDefaultSansSerifTypeface (typeface (0));
    setColour (juce::PopupMenu::backgroundColourId, Sx::dark);
    setColour (juce::PopupMenu::textColourId, Sx::text);
    setColour (juce::PopupMenu::headerTextColourId, Sx::dim);
    setColour (juce::TextEditor::textColourId, Sx::text);
    setColour (juce::TextEditor::backgroundColourId, Sx::dark);
    setColour (juce::TextEditor::highlightColourId, Sx::lime.withAlpha (0.3f));
    setColour (juce::CaretComponent::caretColourId, Sx::lime);
    setColour (juce::AlertWindow::backgroundColourId, Sx::bg);
    setColour (juce::AlertWindow::textColourId, Sx::text);
    setColour (juce::AlertWindow::outlineColourId, Sx::line);
    setColour (juce::Label::textColourId, Sx::text);
}

void SchemLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float start, float end, juce::Slider& s)
{
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float r = (float) juce::jmin (w, h) * 0.5f - 4.f;
    const int dots = r > 15.f ? 26 : 20;
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float fromPos = bipolar ? 0.5f : 0.f;
    for (int k = 0; k < dots; ++k)
    {
        const float t = (float) k / (float) (dots - 1);
        const bool on = t >= juce::jmin (fromPos, pos) - 0.001f && t <= juce::jmax (fromPos, pos) + 0.001f && ! (bipolar && std::abs (pos - 0.5f) < 0.01f && k != dots / 2);
        const auto p = c.getPointOnCircumference (r, start + (end - start) * t);
        const float sz = on ? 3.6f : 2.6f;
        g.setColour (on ? Sx::lime : Sx::line);
        g.fillEllipse (p.x - sz * 0.5f, p.y - sz * 0.5f, sz, sz);
    }
    const float a = start + (end - start) * pos;
    const auto tip = c.getPointOnCircumference (r - 6.f, a);
    const auto l1 = c.getPointOnCircumference (r * 0.28f, a + 2.6f);
    const auto l2 = c.getPointOnCircumference (r * 0.28f, a - 2.6f);
    juce::Path tri; tri.addTriangle (tip, l1, l2);
    g.setColour (s.isMouseOverOrDragging() ? Sx::lime : Sx::text);
    g.fillPath (tri);
}

void SchemLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                         juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f;
    g.setColour (Sx::dim);
    g.fillRect (cx - 1.5f, (float) y, 3.f, (float) h);
    g.setColour (Sx::lime);
    g.fillRect (cx - 1.5f, pos, 3.f, (float) (y + h) - pos);
    g.setColour (s.isMouseOverOrDragging() ? Sx::lime : Sx::text);
    g.fillRect (cx - 6.f, pos - 1.f, 12.f, 2.f);
}

void SchemLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (Sx::dark);
    g.setColour (Sx::line);
    g.drawRect (0, 0, w, h);
}

void SchemLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                          bool isHighlighted, bool isTicked, bool, const juce::String& text,
                                          const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (Sx::dim);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    auto r = area.reduced (3, 1);
    if (isTicked) { g.setColour (Sx::text); g.fillRect (r); }
    else if (isHighlighted && isActive) { g.setColour (Sx::limeFill); g.fillRect (r); }
    g.setColour (isTicked ? Sx::dark : (isActive ? Sx::text : Sx::dim));
    g.setFont (getPopupMenuFont());
    g.drawText (text, r.withTrimmedLeft (10), juce::Justification::centredLeft);
}

void SchemLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setColour (Sx::dim);
    g.setFont (monoFont (11.f));
    g.drawText (name, area.reduced (12, 0), juce::Justification::bottomLeft);
}

juce::Font SchemLookAndFeel::getPopupMenuFont() { return monoFont (13.f); }

void SchemLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    if (over) { g.setColour (Sx::limeFill); g.fillRect (b.getLocalBounds()); }
}

void SchemLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (monoFont (13.f));
    g.setColour (Sx::dim);
    g.drawText ("[", b.getLocalBounds().reduced (4, 0), juce::Justification::centredLeft);
    g.drawText ("]", b.getLocalBounds().reduced (4, 0), juce::Justification::centredRight);
    g.setColour (Sx::text);
    g.drawText (b.getButtonText().toLowerCase(), b.getLocalBounds(), juce::Justification::centred);
}

void SchemLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (Sx::dark);
    g.fillRect (0, 0, w, h);
}

void SchemLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t)
{
    g.setColour (t.hasKeyboardFocus (true) ? Sx::lime : Sx::line);
    g.drawRect (0, 0, w, h);
}

juce::Font SchemLookAndFeel::getAlertWindowTitleFont() { return monoFont (15.f, true); }
juce::Font SchemLookAndFeel::getAlertWindowMessageFont() { return monoFont (13.f); }

//==============================================================================
int Bracket::idealWidth() const
{
    if (kind == Wave) return 44;
    if (kind == Fraction) return 44;
    return (int) std::ceil (textWidth (monoFont (fontSize), getButtonText()) + fontSize * 1.9f);
}

void Bracket::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat();
    const bool on = getToggleState();

    if (kind == Wave)
    {
        auto b = r.reduced (0.5f);
        if (on) { g.setColour (Sx::text); g.fillRect (b); }
        g.setColour (on ? Sx::text : (over ? Sx::text : Sx::dim));
        g.drawRect (b, 1.f);
        juce::Path p;
        for (int k = 0; k <= 40; ++k)
        {
            const float t = (float) k / 40.f;
            const float ph = std::fmod (t * 2.f, 1.f);
            float v = 0.f;
            switch (wave)
            {
                case 0: v = 1.f - 2.f * ph; break;
                case 1: v = ph < 0.5f ? 1.f : -1.f; break;
                case 2: v = std::sin (t * 4.f * juce::MathConstants<float>::pi); break;
                case 3: v = 1.f - 4.f * std::abs (ph - 0.5f); break;
                default: v = ph < 0.25f ? 1.f : -1.f; break;
            }
            const float px = b.getX() + 6.f + t * (b.getWidth() - 12.f), py = b.getCentreY() - v * b.getHeight() * 0.28f;
            if (k == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        g.setColour (on ? Sx::dark : Sx::text);
        g.strokePath (p, juce::PathStrokeType (1.3f));
        return;
    }

    if (kind == Fraction)
    {
        const auto col = on ? Sx::lime : (over ? Sx::text.brighter (0.2f) : Sx::text);
        for (int k = 0; k < 5; ++k)
        {
            g.setColour (on && k < 4 ? Sx::lime : Sx::line);
            g.fillEllipse (r.getCentreX() - 14.f + (float) k * 7.f - 1.6f, r.getY() + 4.f, 3.2f, 3.2f);
        }
        g.setColour (col);
        g.setFont (monoFont (13.f));
        g.drawText (num, r.withY (r.getY() + 14.f).withHeight (18.f), juce::Justification::centred);
        g.fillRect (r.getCentreX() - 8.f, r.getY() + 34.f, 16.f, 1.2f);
        g.drawText (den, r.withY (r.getY() + 37.f).withHeight (18.f), juce::Justification::centred);
        return;
    }

    const auto f = monoFont (fontSize);
    if (on)
    {
        g.setColour (Sx::text);
        g.fillRect (r);
        g.setColour (Sx::dark);
        g.setFont (f);
        g.drawText (getButtonText(), r, juce::Justification::centred);
        return;
    }
    if (over) { g.setColour (Sx::limeFill.withAlpha (0.6f)); g.fillRect (r); }
    g.setFont (f);
    g.setColour (Sx::dim);
    g.drawText ("[", r.withTrimmedLeft (1.f), juce::Justification::centredLeft);
    g.drawText ("]", r.withTrimmedRight (1.f), juce::Justification::centredRight);
    g.setColour (isEnabled() ? Sx::text : Sx::dim);
    g.drawText (getButtonText(), r, juce::Justification::centred);
}

//==============================================================================
ChoiceRow::ChoiceRow (juce::AudioProcessorValueTreeState& a, const juce::String& id, juce::StringArray labels,
                      float size, Bracket::Kind kind, std::vector<int> vals)
    : values (std::move (vals))
{
    if (values.empty()) for (int i = 0; i < labels.size(); ++i) values.push_back (i);
    for (int i = 0; i < labels.size(); ++i)
    {
        auto b = std::make_unique<Bracket> (labels[i], size, kind);
        if (kind == Bracket::Wave) b->wave = i;
        if (kind == Bracket::Fraction)
        {
            b->num = labels[i].upToFirstOccurrenceOf ("/", false, false);
            b->den = labels[i].fromFirstOccurrenceOf ("/", false, false);
        }
        b->onClick = [this, i] { select (i); };
        addAndMakeVisible (*b);
        buttons.push_back (std::move (b));
    }
    att = std::make_unique<juce::ParameterAttachment> (*a.getParameter (id), [this] (float v) { update (v); }, nullptr);
    att->sendInitialUpdate();
}

void ChoiceRow::select (int i)
{
    att->setValueAsCompleteGesture ((float) values[(size_t) i]);
    if (onChange) onChange();
}

void ChoiceRow::update (float v)
{
    const int iv = juce::roundToInt (v);
    int best = 0;
    for (int i = 0; i < (int) values.size(); ++i) if (values[(size_t) i] <= iv) best = i;
    current = best;
    for (int i = 0; i < (int) buttons.size(); ++i) buttons[(size_t) i]->setToggleState (i == best, juce::dontSendNotification);
    repaint();
}

int ChoiceRow::idealWidth() const
{
    int w = 0;
    for (auto& b : buttons) w += b->idealWidth() + gap;
    return w - gap;
}

void ChoiceRow::resized()
{
    int x = 0;
    for (auto& b : buttons)
    {
        const int w = b->idealWidth();
        b->setBounds (x, 0, w, getHeight());
        x += w + gap;
    }
}

//==============================================================================
ChoicePopup::ChoicePopup (juce::AudioProcessorValueTreeState& a, const juce::String& id, float size, bool lw)
    : choice (dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id))), fontSize (size), lower (lw)
{
    att = std::make_unique<juce::ParameterAttachment> (*a.getParameter (id), [this] (float) { repaint(); }, nullptr);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

int ChoicePopup::idealWidth() const
{
    const auto f = monoFont (fontSize);
    float w = textWidth (f, prefix.isEmpty() ? juce::String() : prefix + " ");
    float m = 0;
    for (auto& c : choice->choices) m = juce::jmax (m, textWidth (f, lower ? c.toLowerCase() : c));
    return (int) std::ceil (w + m + fontSize * 1.9f);
}

void ChoicePopup::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto f = monoFont (fontSize);
    g.setFont (f);
    if (prefix.isNotEmpty())
    {
        g.setColour (Sx::dim);
        g.drawText (prefix, r, juce::Justification::centredLeft);
        r.removeFromLeft (textWidth (f, prefix + " "));
    }
    auto txt = choice->getCurrentChoiceName();
    if (lower) txt = txt.toLowerCase();
    const float w = textWidth (f, txt) + fontSize * 1.9f;
    auto b = r.withWidth (w);
    if (isMouseOver()) { g.setColour (Sx::limeFill.withAlpha (0.6f)); g.fillRect (b); }
    g.setColour (Sx::dim);
    g.drawText ("[", b, juce::Justification::centredLeft);
    g.drawText ("]", b, juce::Justification::centredRight);
    g.setColour (Sx::text);
    g.drawText (txt, b, juce::Justification::centred);
}

void ChoicePopup::mouseUp (const juce::MouseEvent&)
{
    juce::PopupMenu m;
    for (int i = 0; i < choice->choices.size(); ++i)
        m.addItem (i + 1, lower ? choice->choices[i].toLowerCase() : choice->choices[i], true, i == choice->getIndex());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r)
    {
        if (r > 0) { att->setValueAsCompleteGesture ((float) (r - 1)); if (onUserChange) onUserChange(); }
    });
}

//==============================================================================
Dial::Dial (juce::AudioProcessorValueTreeState& a, const juce::String& id, const juce::String& l) : label (l)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true);
    addAndMakeVisible (slider);
    slider.addMouseListener (this, false);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (a, id, slider);

    auto* param = a.getParameter (id);
    auto pct = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)); };
    if (dynamic_cast<juce::AudioParameterInt*> (param) != nullptr)
        slider.textFromValueFunction = [] (double v) { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i); };
    else if (id == "volume" || id == "s_level")
        slider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + "db"; };
    else
        slider.textFromValueFunction = pct;
    if (id == "bassOct") slider.textFromValueFunction = [] (double v) { return "-" + juce::String (juce::roundToInt (v)); };
    if (id == "s_cut") slider.textFromValueFunction = [] (double v) { return v >= 1000.0 ? juce::String (v / 1000.0, 1) + "k" : juce::String (juce::roundToInt (v)); };
    if (id == "s_aa" || id == "s_ad" || id == "s_ar" || id == "s_fa" || id == "s_fd" || id == "s_fr")
        slider.textFromValueFunction = [] (double v) { return v < 1.0 ? juce::String (juce::roundToInt (v * 1000.0)) + "ms" : juce::String (v, 2) + "s"; };
    if (id == "s_lrate") slider.textFromValueFunction = [] (double v) { return juce::String (v, v < 1.0 ? 2 : 1) + "hz"; };
    if (id == "s_fine") slider.textFromValueFunction = [] (double v) { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i) + "ct"; };
    if (id == "s_fenv") slider.textFromValueFunction = [] (double v) { const int i = juce::roundToInt (v * 100.0); return (i > 0 ? "+" : "") + juce::String (i); };
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.onValueChange = [this] { repaint(); };
}

void Dial::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (16);
    const int s = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (s, s));
}

void Dial::paint (juce::Graphics& g)
{
    const bool active = slider.isMouseOverOrDragging();
    g.setColour (active ? Sx::lime : Sx::dim);
    g.setFont (monoFont (11.f));
    g.drawText (active ? slider.getTextFromValue (slider.getValue()) : label, getLocalBounds().removeFromBottom (16), juce::Justification::centred);
}

//==============================================================================
void PadButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 4.f;
    const float alpha = (dimmed && ! zoneHeld) ? 0.35f : 1.f;
    const bool on = getToggleState() || zoneHeld;
    if (on)
    {
        g.setColour (Sx::lime.withAlpha (alpha));
        g.fillEllipse (c.x - r + 2.f, c.y - r + 2.f, (r - 2.f) * 2.f, (r - 2.f) * 2.f);
    }
    else if (over || down)
    {
        g.setColour (Sx::limeFill.withAlpha (down ? 1.f : 0.5f));
        g.fillEllipse (c.x - r + 2.f, c.y - r + 2.f, (r - 2.f) * 2.f, (r - 2.f) * 2.f);
    }
    dottedRing (g, c, r, 28, 2.f, Sx::line.withAlpha (alpha));
    if (zoneHeld)
    {
        g.setColour (Sx::text);
        g.drawEllipse (c.x - r - 3.f, c.y - r - 3.f, (r + 3.f) * 2.f, (r + 3.f) * 2.f, 1.5f);
    }
    g.setColour ((on ? Sx::dark : Sx::text).withMultipliedAlpha (alpha));
    g.setFont (monoFont (13.f, on));
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred);
}

void DotToggle::paintButton (juce::Graphics& g, bool over, bool)
{
    const bool on = getToggleState();
    auto r = getLocalBounds().toFloat();
    g.setColour (on ? Sx::lime : Sx::dim);
    g.fillEllipse (r.getX(), r.getCentreY() - 3.5f, 7.f, 7.f);
    g.setColour (on || over ? Sx::text : Sx::dim);
    g.setFont (monoFont (12.f));
    g.drawText (getButtonText(), r.withTrimmedLeft (12.f), juce::Justification::centredLeft);
}

//==============================================================================
ChordScreen::ChordScreen (OhRightChordsProcessor& p) : sound (p.apvts, "preset", 12.f), proc (p)
{
    addAndMakeVisible (sound);
}

void ChordScreen::resized()
{
    sound.setBounds (90, 8, sound.idealWidth(), 22);
}

juce::Rectangle<int> ChordScreen::dragArea() const
{
    return { getWidth() - 160, getHeight() - 30, 148, 22 };
}

void ChordScreen::tick()
{
    std::vector<int> now;
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    for (int n = 0; n < 128; ++n)
        if (n < 64 ? ((lo >> n) & 1ull) : ((hi >> (n - 64)) & 1ull)) now.push_back (n);
    if (! now.empty()) lastNotes = now;
    repaint();
}

void ChordScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || lastNotes.empty() || ! dragArea().contains (e.getMouseDownPosition())) return;
    dragging = true;
    const int root = proc.dispRoot.load();
    const juce::String name = root >= 0 ? juce::String (noteName (root)) + juce::String (chordSuffix (proc.dispMask.load())) : "acorde";

    juce::MidiMessageSequence seq;
    for (int n : lastNotes)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0.0);
        seq.addEvent (juce::MidiMessage::noteOff (1, n), 3840.0);
    }
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (960);
    mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OhRightChords");
    dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (name.replace ("#", "sharp")) + ".mid");
    f.deleteFile();
    {
        juce::FileOutputStream out (f);
        if (out.openedOk()) mf.writeTo (out);
    }
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

void ChordScreen::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Sx::line);
    g.drawRect (b.reduced (0.7f), 1.4f);

    auto& a = proc.apvts;
    auto val = [&a] (const char* id) { return a.getRawParameterValue (id)->load(); };
    const bool keyOn = val ("keyOn") > 0.5f;
    const int keyRoot = (int) val ("keyRoot"), sc = (int) val ("scale");
    const int spelling = keyOn ? (keyPrefersFlats (keyRoot, sc) ? 2 : 1) : 0;
    const int root = proc.dispRoot.load();
    const uint32_t mask = proc.dispMask.load();
    const bool held = proc.dispHeld.load();
    const auto f12 = monoFont (12.f);

    // campos de arriba
    const juce::String nameStr = root >= 0 ? juce::String (noteName (root, spelling)) + juce::String (chordSuffix (mask)) : "-";
    g.setFont (f12);
    const float nw = textWidth (f12, nameStr) + 22.f;
    g.setColour (Sx::dim);
    g.drawText ("[", juce::Rectangle<float> (12.f, 8.f, nw, 22.f), juce::Justification::centredLeft);
    g.drawText ("]", juce::Rectangle<float> (12.f, 8.f, nw, 22.f), juce::Justification::centredRight);
    g.setColour (Sx::text);
    g.drawText (nameStr, juce::Rectangle<float> (12.f, 8.f, nw, 22.f), juce::Justification::centred);
    juce::String right = keyOn ? juce::String (noteName (keyRoot, spelling)).toLowerCase() + " " + U (scales()[(size_t) sc].name).toLowerCase()
                               : U ("crom\xc3\xa1tico");
    if (auto* st = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter ("style")))
        if (st->getIndex() > 0) right << "  " << st->getCurrentChoiceName().toLowerCase();
    g.drawText (right, b.reduced (14.f, 8.f).removeFromTop (22.f), juce::Justification::centredRight);

    // nombre grande
    if (root < 0)
    {
        g.setColour (Sx::dim);
        g.setFont (monoFont (14.f));
        g.drawText (U ("toc\xc3\xa1 una nota"), juce::Rectangle<float> (20.f, 80.f, 240.f, 40.f), juce::Justification::centredLeft);
    }
    else
    {
        const juce::String rootName (noteName (root, spelling));
        const juce::String suffix (chordSuffix (mask));
        int split = 0;
        while (split < suffix.length() && juce::CharacterFunctions::isLetter (suffix[split])) ++split;
        const auto bigPart = rootName + suffix.substring (0, split);
        const auto supPart = suffix.substring (split);
        float size = 132.f;
        while (size > 60.f && textWidth (tallFont (size), bigPart) + textWidth (tallFont (size * 0.5f), supPart) > 236.f) size -= 4.f;
        const auto col = held ? Sx::lime : Sx::lime.withAlpha (0.45f);
        g.setColour (col);
        g.setFont (tallFont (size));
        g.drawSingleLineText (bigPart, 20, 160);
        if (supPart.isNotEmpty())
        {
            g.setFont (tallFont (size * 0.5f));
            g.drawSingleLineText (supPart, 24 + (int) textWidth (tallFont (size), bigPart), 160 - (int) (size * 0.55f));
        }
        // notas y su función
        std::vector<std::pair<juce::String, juce::String>> tones;
        for (int i = 0; i < 24; ++i)
            if ((mask >> i) & 1u) tones.push_back ({ juce::String (noteName (root + i, spelling)), intervalName (i) });
        for (size_t i = 0; i < tones.size() && i < 6; ++i)
        {
            const float x = 22.f + (float) i * 40.f;
            g.setColour (Sx::text);
            g.setFont (monoFont (15.f, true));
            g.drawText (tones[i].first, juce::Rectangle<float> (x, 168.f, 40.f, 20.f), juce::Justification::centredLeft);
            g.setColour (Sx::dim);
            g.setFont (monoFont (11.f));
            g.drawText (tones[i].second, juce::Rectangle<float> (x, 190.f, 40.f, 16.f), juce::Justification::centredLeft);
        }
    }

    // teclado de dos octavas con las notas que suenan
    const float kx0 = 270.f, ky0 = 46.f, kx1 = b.getRight() - 18.f, ky1 = 176.f;
    int maxN = 72;
    if (! lastNotes.empty()) maxN = lastNotes.back();
    const int start = juce::jlimit (0, 103, ((maxN - 19) / 12) * 12);
    const int end = start + 24;
    std::vector<int> whites;
    for (int n = start; n < end; ++n) if (! juce::MidiMessage::isMidiNoteBlack (n)) whites.push_back (n);
    const float kw = (kx1 - kx0) / (float) whites.size();
    auto isLit = [this] (int n) { return std::find (lastNotes.begin(), lastNotes.end(), n) != lastNotes.end(); };
    std::map<int, float> pos;
    for (size_t i = 0; i < whites.size(); ++i)
    {
        const float x = kx0 + (float) i * kw;
        pos[whites[i]] = x;
        if (isLit (whites[i])) { g.setColour (held ? Sx::lime : Sx::lime.withAlpha (0.45f)); g.fillRect (x, ky0, kw, ky1 - ky0); }
        g.setColour (Sx::line);
        g.drawRect (juce::Rectangle<float> (x, ky0, kw, ky1 - ky0), 1.f);
    }
    for (int n = start; n < end; ++n)
        if (juce::MidiMessage::isMidiNoteBlack (n) && pos.count (n - 1))
        {
            const auto r = juce::Rectangle<float> (pos[n - 1] + kw * 0.68f, ky0, kw * 0.62f, (ky1 - ky0) * 0.6f);
            g.setColour (isLit (n) ? (held ? Sx::lime : Sx::lime.withAlpha (0.45f)) : Sx::dark);
            g.fillRect (r);
            g.setColour (Sx::line);
            g.drawRect (r, 1.f);
        }
    g.setFont (monoFont (10.f));
    g.setColour (Sx::dim);
    juce::String info = "voicing " + juce::String (juce::roundToInt (val ("voicing")));
    if (! lastNotes.empty()) info << "   " << spanishNote (lastNotes.front()) << " - " << spanishNote (lastNotes.back());
    g.drawText (info, juce::Rectangle<float> (kx0, ky1 + 6.f, kx1 - kx0, 14.f), juce::Justification::centredLeft);

    // arrastrar midi
    const auto da = dragArea().toFloat();
    g.setFont (f12);
    g.setColour (lastNotes.empty() ? Sx::dim : Sx::text);
    g.drawText ("[ arrastrar midi ]", da, juce::Justification::centredRight);
}

//==============================================================================
void SynthScreen::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Sx::line);
    g.drawRect (b.reduced (0.7f), 1.4f);
    auto& a = proc.apvts;
    auto val = [&a] (const char* id) { return a.getRawParameterValue (id)->load(); };
    const int type = (int) val ("s_ftype");
    const float cut = val ("s_cut"), res = val ("s_res");
    const bool custom = (int) val ("preset") == kCustomSound;

    static const char* types[3] = { "pasabajos", "pasaaltos", "pasabanda" };
    g.setFont (monoFont (12.f));
    auto field = [&g] (float x, const juce::String& s)
    {
        const float w = textWidth (monoFont (12.f), s) + 22.f;
        g.setColour (Sx::dim);
        g.drawText ("[", juce::Rectangle<float> (x, 8.f, w, 22.f), juce::Justification::centredLeft);
        g.drawText ("]", juce::Rectangle<float> (x, 8.f, w, 22.f), juce::Justification::centredRight);
        g.setColour (Sx::text);
        g.drawText (s, juce::Rectangle<float> (x, 8.f, w, 22.f), juce::Justification::centred);
        return w;
    };
    float x = 12.f;
    x += field (x, types[juce::jlimit (0, 2, type)]) + 10.f;
    field (x, cut >= 1000.f ? juce::String (cut / 1000.f, 1) + " khz" : juce::String (juce::roundToInt (cut)) + " hz");
    g.setColour (custom ? Sx::lime : Sx::dim);
    g.drawText (custom ? "mi sinte" : U ("toc\xc3\xa1 una perilla para usarlo"), b.reduced (14.f, 8.f).removeFromTop (22.f), juce::Justification::centredRight);

    // curva del filtro
    const float gx0 = 16.f, gx1 = 270.f, gy0 = 44.f, gy1 = b.getHeight() - 30.f;
    g.setColour (Sx::dim);
    for (int k = 0; k <= 4; ++k) { const float xx = gx0 + (gx1 - gx0) * (float) k / 4.f; g.drawVerticalLine ((int) xx, gy0, gy1); }
    g.setColour (Sx::line);
    g.drawHorizontalLine ((int) gy1, gx0, gx1);
    const float q = 0.5f + res * 11.f;
    juce::Path curve, fill;
    for (int k = 0; k <= 160; ++k)
    {
        const float t = (float) k / 160.f;
        const float fq = 20.f * std::pow (1000.f, t);
        const float rr = fq / juce::jmax (20.f, cut);
        const float den = std::sqrt ((1.f - rr * rr) * (1.f - rr * rr) + (rr / q) * (rr / q));
        float mag = type == 1 ? (rr * rr) / den : type == 2 ? (rr / q) / den : 1.f / den;
        const float db = 20.f * std::log10 (juce::jmax (1.0e-5f, mag));
        const float y = juce::jlimit (gy0, gy1, gy0 + (gy1 - gy0) * (0.35f - db / 50.f));
        const float xx = gx0 + (gx1 - gx0) * t;
        if (k == 0) { curve.startNewSubPath (xx, y); fill.startNewSubPath (xx, gy1); fill.lineTo (xx, y); }
        else { curve.lineTo (xx, y); fill.lineTo (xx, y); }
    }
    fill.lineTo (gx1, gy1); fill.closeSubPath();
    g.setColour (Sx::limeFill); g.fillPath (fill);
    g.setColour (Sx::lime); g.strokePath (curve, juce::PathStrokeType (1.8f));
    g.setColour (Sx::dim);
    g.setFont (monoFont (9.f));
    g.drawText ("20", juce::Rectangle<float> (gx0, gy1 + 4.f, 40.f, 12.f), juce::Justification::centredLeft);
    g.drawText ("20k", juce::Rectangle<float> (gx1 - 40.f, gy1 + 4.f, 40.f, 12.f), juce::Justification::centredRight);

    // envolventes
    auto adsr = [&] (float x0, float y0, float w, float h, float at, float dc, float su, float rl, const juce::String& lab)
    {
        g.setColour (Sx::dim);
        g.drawRect (juce::Rectangle<float> (x0, y0, w, h), 0.8f);
        g.setFont (monoFont (10.f));
        g.drawText (lab, juce::Rectangle<float> (x0, y0 - 16.f, w, 14.f), juce::Justification::centredLeft);
        auto seg = [] (float t, float maxW) { return maxW * t / (t + 0.6f); };
        const float xa = x0 + seg (at, w * 0.3f), xd = xa + seg (dc, w * 0.3f);
        const float xs = juce::jmax (xd + 8.f, x0 + w * 0.72f), xr = juce::jmin (x0 + w, xs + seg (rl, w * 0.28f) + 2.f);
        const float ys = y0 + 4.f + (h - 4.f) * (1.f - su);
        juce::Path p;
        p.startNewSubPath (x0, y0 + h); p.lineTo (xa, y0 + 4.f); p.lineTo (xd, ys); p.lineTo (xs, ys); p.lineTo (xr, y0 + h);
        g.setColour (Sx::lime);
        g.strokePath (p, juce::PathStrokeType (1.6f));
        g.setColour (Sx::text);
        for (auto pt : { juce::Point<float> (xa, y0 + 4.f), juce::Point<float> (xd, ys), juce::Point<float> (xs, ys) })
            g.fillEllipse (pt.x - 2.5f, pt.y - 2.5f, 5.f, 5.f);
    };
    adsr (300.f, 58.f, 200.f, 62.f, val ("s_aa"), val ("s_ad"), val ("s_as"), val ("s_ar"), "volumen");
    adsr (300.f, 150.f, 200.f, 62.f, val ("s_fa"), val ("s_fd"), val ("s_fs"), val ("s_fr"), "filtro");
}

void LfoView::paint (juce::Graphics& g)
{
    auto& a = proc.apvts;
    const float rate = a.getRawParameterValue ("s_lrate")->load();
    const float depth = a.getRawParameterValue ("s_ldepth")->load();
    const float cycles = juce::jlimit (0.5f, 8.f, rate / 1.5f);
    const float amp = (0.12f + 0.88f * depth) * ((float) getHeight() * 0.45f);
    juce::Path p;
    for (int k = 0; k <= 80; ++k)
    {
        const float t = (float) k / 80.f;
        const float y = (float) getHeight() * 0.5f - amp * std::sin (t * cycles * juce::MathConstants<float>::twoPi);
        if (k == 0) p.startNewSubPath (0.f, y); else p.lineTo (t * (float) getWidth(), y);
    }
    g.setColour (depth > 0.001f ? Sx::lime : Sx::dim);
    g.strokePath (p, juce::PathStrokeType (1.5f));
}

//==============================================================================
juce::File PresetList::userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("OhRight").getChildFile ("OhRightChords").getChildFile ("Presets");
}

PresetList::PresetList (OhRightChordsProcessor& p) : proc (p)
{
    for (auto* b : { &prev, &next, &saveBtn }) { b->fontSize = 12.f; addAndMakeVisible (*b); }
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
    saveBtn.onClick = [this] { save(); };
}

std::vector<PresetList::Entry> PresetList::entries()
{
    std::vector<Entry> e;
    const auto& pt = patches();
    for (int i = 0; i < (int) pt.size(); ++i) e.push_back ({ U (pt[(size_t) i].name), i, {} });
    auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.xml");
    files.sort();
    for (auto& f : files) e.push_back ({ f.getFileNameWithoutExtension(), -1, f });
    return e;
}

int PresetList::visibleRows() const { return juce::jmax (1, (getHeight() - top - 34) / rowH); }

void PresetList::resized()
{
    int x = 0;
    for (auto* b : { &prev, &next, &saveBtn })
    {
        b->setBounds (x, getHeight() - 24, b->idealWidth(), 22);
        x += b->idealWidth() + 4;
    }
}

void PresetList::paint (juce::Graphics& g)
{
    g.setFont (monoFont (11.f));
    g.setColour (Sx::dim);
    g.drawText ("presets", 0, 0, 200, 16, juce::Justification::centredLeft);
    auto e = entries();
    const auto cur = proc.apvts.state.getProperty ("presetName", "Inicial").toString();
    const int rows = visibleRows();
    scroll = juce::jlimit (0, juce::jmax (0, (int) e.size() - rows), scroll);
    for (int i = 0; i < rows && scroll + i < (int) e.size(); ++i)
    {
        const auto& en = e[(size_t) (scroll + i)];
        const int y = top + i * rowH;
        const bool sel = en.name == cur;
        if (sel) { g.setColour (Sx::text); g.fillRect (0, y - 1, getWidth() - 4, rowH - 2); }
        g.setColour (sel ? Sx::dark : (en.factory >= 0 ? Sx::text : Sx::lime));
        g.drawText (juce::String (scroll + i + 1).paddedLeft ('0', 2) + " " + en.name.toLowerCase(),
                    6, y - 1, getWidth() - 12, rowH - 2, juce::Justification::centredLeft);
    }
    if ((int) e.size() > rows)
    {
        g.setColour (Sx::dim);
        const float h = (float) (rows * rowH);
        const float th = h * (float) rows / (float) e.size();
        const float ty = (float) top + (h - th) * (float) scroll / (float) juce::jmax (1, (int) e.size() - rows);
        g.fillRect ((float) getWidth() - 2.f, ty, 2.f, th);
    }
}

void PresetList::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    scroll -= w.deltaY > 0 ? 1 : (w.deltaY < 0 ? -1 : 0);
    repaint();
}

void PresetList::mouseUp (const juce::MouseEvent& ev)
{
    const int row = (ev.y - top + 1) / rowH;
    if (ev.y < top - 1 || row < 0 || row >= visibleRows()) return;
    auto e = entries();
    const int idx = scroll + row;
    if (idx >= (int) e.size()) return;
    if (ev.mods.isPopupMenu() && e[(size_t) idx].factory < 0)
    {
        juce::PopupMenu m;
        m.addItem (1, "borrar");
        const auto en = e[(size_t) idx];
        m.showMenuAsync (juce::PopupMenu::Options(), [this, en] (int r) { if (r == 1) remove (en); });
        return;
    }
    load (e[(size_t) idx]);
}

void PresetList::load (const Entry& en)
{
    if (en.factory >= 0)
        proc.setCurrentProgram (en.factory);
    else if (auto xml = juce::XmlDocument::parse (en.file))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (proc.apvts.state.getType()))
        {
            proc.apvts.replaceState (tree);
            proc.apvts.state.setProperty ("presetName", en.name, nullptr);
        }
    }
    repaint();
}

void PresetList::step (int dir)
{
    auto e = entries();
    if (e.empty()) return;
    const auto cur = proc.apvts.state.getProperty ("presetName").toString();
    int idx = -1;
    for (int i = 0; i < (int) e.size(); ++i) if (e[(size_t) i].name == cur) { idx = i; break; }
    idx = (idx + dir + (int) e.size()) % (int) e.size();
    load (e[(size_t) idx]);
    const int rows = visibleRows();
    if (idx < scroll) scroll = idx;
    if (idx >= scroll + rows) scroll = idx - rows + 1;
    repaint();
}

void PresetList::save()
{
    dialog = std::make_unique<juce::AlertWindow> ("guardar preset", "nombre", juce::MessageBoxIconType::NoIcon, this);
    dialog->setLookAndFeel (&getLookAndFeel());
    dialog->addTextEditor ("name", "", "");
    dialog->addButton ("guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int result)
    {
        const auto name = juce::File::createLegalFileName (dialog->getTextEditorContents ("name").trim());
        dialog.reset();
        if (result != 1 || name.isEmpty()) return;
        userFolder().createDirectory();
        proc.apvts.state.setProperty ("presetName", name, nullptr);
        if (auto xml = proc.apvts.copyState().createXml())
            xml->writeTo (userFolder().getChildFile (name + ".xml"));
        repaint();
    }), false);
}

void PresetList::remove (const Entry& en)
{
    if (en.file.existsAsFile()) en.file.moveToTrash();
    repaint();
}

//==============================================================================
bool SchemKeyboard::lit (int n) const
{
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    return n < 64 ? ((lo >> n) & 1ull) != 0 : ((hi >> (n - 64)) & 1ull) != 0;
}

bool SchemKeyboard::inZone (int n) const
{
    return proc.apvts.getRawParameterValue ("zone")->load() > 0.5f
           && n >= OhRightChordsProcessor::kZoneLow && n <= OhRightChordsProcessor::kZoneHigh;
}

void SchemKeyboard::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool over, juce::Colour, juce::Colour)
{
    const bool zone = inZone (note);
    g.setColour (Sx::bg);
    g.fillRect (area);
    if ((lit (note) && ! zone) || down) { g.setColour (zone ? Sx::text : Sx::lime); g.fillRect (area); }
    else if (over) { g.setColour (Sx::limeFill.withAlpha (0.5f)); g.fillRect (area); }
    g.setColour (Sx::line);
    g.drawRect (area, 1.f);
    static const char* labels[8] = { "dim", "min", "maj", "sus", "6", "m7", "M7", "9" };
    int zi = -1;
    switch (note) { case 36: zi = 0; break; case 38: zi = 1; break; case 40: zi = 2; break; case 41: zi = 3; break;
                    case 43: zi = 4; break; case 45: zi = 5; break; case 47: zi = 6; break; case 48: zi = 7; break; default: break; }
    g.setFont (monoFont (9.f));
    g.setColour (down ? Sx::dark : Sx::dim);
    if (zone && zi >= 0) g.drawText (labels[zi], area.removeFromBottom (18.f), juce::Justification::centred);
    else if (note % 12 == 0) g.drawText ("c" + juce::String (note / 12 - 2), area.removeFromBottom (18.f), juce::Justification::centred);
}

void SchemKeyboard::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool over, juce::Colour)
{
    const bool zone = inZone (note);
    g.setColour ((lit (note) && ! zone) || down ? Sx::lime : (over ? Sx::limeFill : Sx::dark));
    g.fillRect (area);
    g.setColour (Sx::line);
    g.drawRect (area, 1.f);
}

//==============================================================================
OhRightChordsEditor::OhRightChordsEditor (OhRightChordsProcessor& p)
    : AudioProcessorEditor (&p), proc (p), presets (p), chordScreen (p), synthScreen (p),
      keyRoot (p.apvts, "keyRoot", 11.f), scale (p.apvts, "scale", 11.f), delayTime (p.apvts, "dly_time", 10.f, false),
      styleRow (p.apvts, "style", { "normal", "strum", "slop", "arp", "harp" }, 12.f, Bracket::Text, { 0, 1, 3, 4, 6 }),
      rateRow (p.apvts, "rate", { "1/4", "1/8", "1/8t", "1/16", "1/16t", "1/32" }, 12.f, Bracket::Fraction),
      patternRow (p.apvts, "pattern", { "arriba", "abajo", "ida y vuelta", "azar" }, 10.f),
      bassRow (p.apvts, "bassMode", { "off", U ("ra\xc3\xadz"), "nota" }, 12.f),
      playRow (p.apvts, "playStyle", { "simple", "avanzado", "libre" }, 11.f),
      voicing (p.apvts, "voicing", "voicing"), transpose (p.apvts, "transpose", "transp"),
      octave (p.apvts, "octave", "oct"), volume (p.apvts, "volume", "vol"), speed (p.apvts, "speed", "veloc"),
      chorus (p.apvts, "chorus", "chorus"), delay (p.apvts, "dly_mix", "delay"), repeat (p.apvts, "dly_fb", "repet"),
      reverb (p.apvts, "reverb", "reverb"), tone (p.apvts, "tone", "tono"), attack (p.apvts, "attack", "ataque"),
      release (p.apvts, "release", "soltar"), bassOct (p.apvts, "bassOct", "oct"), bassVol (p.apvts, "bassVol", "vol"),
      wave1 (p.apvts, "s_w1", { "sierra", "cuadrada", "seno", "triangulo", "pulso" }, 12.f, Bracket::Wave),
      wave2 (p.apvts, "s_w2", { "sierra", "cuadrada", "seno", "triangulo", "pulso" }, 12.f, Bracket::Wave),
      ftype (p.apvts, "s_ftype", { "lp", "hp", "bp" }, 12.f),
      lfoDest (p.apvts, "s_ltgt", { "afin", "filtro", "vol" }, 10.f),
      o1 (p.apvts, "s_o1", "oct 1"), o2 (p.apvts, "s_o2", "oct 2"), semi (p.apvts, "s_semi", "semi"), fine (p.apvts, "s_fine", "fino"),
      mix (p.apvts, "s_mix", "mezcla"), sub (p.apvts, "s_sub", "sub"), noise (p.apvts, "s_noise", "ruido"),
      uni (p.apvts, "s_uni", "unison"), det (p.apvts, "s_det", "detune"), fm (p.apvts, "s_fm", "fm"),
      glide (p.apvts, "s_glide", "glide"), level (p.apvts, "s_level", "nivel"),
      cut (p.apvts, "s_cut", "corte"), res (p.apvts, "s_res", "reso"), drive (p.apvts, "s_drive", "drive"), fenv (p.apvts, "s_fenv", "env"),
      lrate (p.apvts, "s_lrate", "veloc"), ldepth (p.apvts, "s_ldepth", "cant"),
      lfo (p), keyboard (p)
{
    setLookAndFeel (&lnf);
    delayTime.prefix = "delay";

    // pestañas
    for (auto* t : { &tabTocar, &tabSinte }) { t->setClickingTogglesState (true); t->setRadioGroupId (91); addAndMakeVisible (*t); }
    tabTocar.onClick = [this] { showPage (0); };
    tabSinte.onClick = [this] { showPage (1); };

    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sound", soundDot));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "midiOut", midiDot));
    for (juce::Component* c : { (juce::Component*) &soundDot, (juce::Component*) &midiDot, (juce::Component*) &presets, (juce::Component*) &keyboard })
        addAndMakeVisible (c);

    // pads
    const char* names[8] = { "dim", "min", "maj", "sus", "6", "m7", "M7", "9" };
    for (int i = 0; i < 8; ++i)
    {
        pads[(size_t) i] = std::make_unique<PadButton> (names[i]);
        btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            p.apvts, i < 4 ? ID::types[i] : ID::exts[i - 4], *pads[(size_t) i]));
        pages[0].push_back (pads[(size_t) i].get());
    }
    for (auto* b : { &zoneBtn, &secretBtn, &keyOnBtn, &monoBtn }) b->setClickingTogglesState (true);
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "zone", zoneBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "secret", secretBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "keyOn", keyOnBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "s_mono", monoBtn));
    zoneBtn.onClick = [this] { keyboard.repaint(); };

    // estilo + 2 octavas
    twoOct.setClickingTogglesState (true);
    styleRow.onChange = [this] { syncStyle(); };
    twoOct.onClick = [this] { syncStyle(); };

    pages[0].insert (pages[0].end(), { &chordScreen, &zoneBtn, &secretBtn, &keyOnBtn, &keyRoot, &scale, &styleRow, &twoOct,
                                       &rateRow, &patternRow, &speed, &chorus, &delay, &repeat, &reverb, &tone, &attack, &release,
                                       &delayTime, &bassRow, &bassOct, &bassVol, &playRow, &voicing, &transpose, &octave, &volume });

    const char* envIds[8] = { "s_aa", "s_ad", "s_as", "s_ar", "s_fa", "s_fd", "s_fs", "s_fr" };
    for (int i = 0; i < 8; ++i)
    {
        envSliders[(size_t) i] = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::NoTextBox);
        envAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, envIds[i], *envSliders[(size_t) i]));
        envSliders[(size_t) i]->addMouseListener (&switcher, false);
        pages[1].push_back (envSliders[(size_t) i].get());
    }
    pages[1].insert (pages[1].end(), { &synthScreen, &lfo, &lrate, &ldepth, &lfoDest, &wave1, &wave2, &o1, &o2, &semi, &fine, &mix,
                                       &sub, &noise, &uni, &det, &fm, &glide, &level, &monoBtn, &ftype, &cut, &res, &drive, &fenv });
    for (auto& pg : pages) for (auto* c : pg) addChildComponent (c);

    for (Dial* d : { &o1, &o2, &semi, &fine, &mix, &sub, &noise, &uni, &det, &fm, &glide, &level, &cut, &res, &drive, &fenv, &lrate, &ldepth })
        d->slider.addMouseListener (&switcher, false);
    for (ChoiceRow* r : { &wave1, &wave2, &ftype, &lfoDest })
        for (auto& b : r->buttons) b->addMouseListener (&switcher, false);
    monoBtn.addMouseListener (&switcher, false);

    keyboard.setAvailableRange (36, 96);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (3);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, Sx::bg);
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, Sx::dark);
    keyboard.setWantsKeyboardFocus (false);

    tabTocar.setToggleState (true, juce::dontSendNotification);
    showPage (0);
    setSize (1100, 728);
    startTimerHz (30);
}

OhRightChordsEditor::~OhRightChordsEditor() { setLookAndFeel (nullptr); }

void OhRightChordsEditor::SwitchToSynth::mouseDown (const juce::MouseEvent&)
{
    if ((int) proc.apvts.getRawParameterValue ("preset")->load() != kCustomSound)
    {
        auto* prm = proc.apvts.getParameter ("preset");
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) kCustomSound));
    }
}

void OhRightChordsEditor::syncStyle()
{
    const int ui = styleRow.current; // 0 normal 1 strum 2 slop 3 arp 4 harp
    static const int base[5] = { 0, 1, 3, 4, 6 };
    int v = base[ui];
    if (twoOct.getToggleState() && ui == 1) v = 2;
    if (twoOct.getToggleState() && ui == 3) v = 5;
    auto* prm = proc.apvts.getParameter ("style");
    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v));
}

void OhRightChordsEditor::showPage (int pg)
{
    page = pg;
    (pg == 0 ? tabTocar : tabSinte).setToggleState (true, juce::dontSendNotification);
    for (int i = 0; i < 2; ++i) for (auto* c : pages[i]) c->setVisible (i == pg);
    repaint();
}

void OhRightChordsEditor::timerCallback()
{
    const int zt = proc.zoneType.load(), ze = proc.zoneExt.load();
    const bool keyOn = proc.apvts.getRawParameterValue ("keyOn")->load() > 0.5f;
    for (int i = 0; i < 8; ++i)
    {
        auto& pd = *pads[(size_t) i];
        const bool held = i < 4 ? ((zt >> i) & 1) != 0 : ((ze >> (i - 4)) & 1) != 0;
        const bool dim = i < 4 && keyOn;
        if (pd.zoneHeld != held || pd.dimmed != dim) { pd.zoneHeld = held; pd.dimmed = dim; pd.repaint(); }
    }
    const int st = (int) proc.apvts.getRawParameterValue ("style")->load();
    const bool two = st == 2 || st == 5;
    if (twoOct.getToggleState() != two) twoOct.setToggleState (two, juce::dontSendNotification);
    twoOct.setEnabled (styleRow.current == 1 || styleRow.current == 3);

    static juce::String lastName;
    const auto name = proc.apvts.state.getProperty ("presetName").toString();
    if (name != lastName) { lastName = name; presets.repaint(); }

    static uint64_t lastLo = 0, lastHi = 0;
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    if (lo != lastLo || hi != lastHi) { lastLo = lo; lastHi = hi; keyboard.repaint(); }

    if (page == 0) chordScreen.tick();
    else { synthScreen.repaint(); lfo.repaint(); }
}

void OhRightChordsEditor::buildTexture()
{
    texture = juce::Image (juce::Image::RGB, getWidth(), getHeight(), true);
    juce::Graphics g (texture);
    g.fillAll (Sx::bg);
    juce::Random rnd (4);
    for (int i = 0; i < getWidth() * getHeight() / 3; ++i)
    {
        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.025f + rnd.nextFloat() * 0.03f));
        g.fillRect (rnd.nextInt (getWidth()), rnd.nextInt (getHeight()), 1, 1);
    }
}

void OhRightChordsEditor::label (juce::Graphics& g, int x, int y, const juce::String& s)
{
    g.setColour (Sx::dim);
    g.setFont (monoFont (11.f));
    g.drawText (s, x, y, 300, 14, juce::Justification::centredLeft);
}

void OhRightChordsEditor::paint (juce::Graphics& g)
{
    if (! texture.isValid() || texture.getWidth() != getWidth()) buildTexture();
    g.drawImageAt (texture, 0, 0);

    g.setColour (Sx::dim);
    g.drawRect (16, 16, 1068, 696, 1);
    g.setFont (monoFont (13.f, true));
    g.setColour (Sx::text);
    g.drawText ("ohright", 32, 24, 80, 20, juce::Justification::centredLeft);
    g.setFont (monoFont (13.f));
    g.setColour (Sx::dim);
    g.drawText ("/ chords", 96, 24, 100, 20, juce::Justification::centredLeft);

    // marca en línea
    if (page == 0)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (tallFont (150.f, true), "OHR", 790.f, 196.f);
        juce::Path mark; ga.createPath (mark);
        g.setColour (Sx::line);
        g.strokePath (mark, juce::PathStrokeType (1.f));
    }

    // zona de control
    g.setColour (Sx::lime);
    const float kw = (float) keyboard.getWidth() / 36.f;
    g.fillRect ((float) keyboard.getX(), (float) keyboard.getY() - 8.f, kw * 8.f, 1.4f);
    label (g, keyboard.getX() + (int) (kw * 8.f) + 8, keyboard.getY() - 15, "zona de control");

    if (page == 0)
    {
        label (g, 32, 334, "tipo");
        label (g, 32, 426, U ("extensi\xc3\xb3n"));
        g.setColour (Sx::dim);
        g.drawRect (26, 352, 304, 68, 1);
        g.drawRect (26, 444, 304, 68, 1);
        g.setFont (monoFont (9.f));
        const char* hints[4] = { "c1/g1", "d1/a1", "e1/b1", "f1/c2" };
        for (int i = 0; i < 4; ++i) g.drawText (hints[i], 64 + i * 74 - 30, 518, 60, 12, juce::Justification::centred);

        label (g, 370, 334, "estilo");
        label (g, 370, 400, "ritmo");
        g.setColour (Sx::line);
        g.drawRect (364, 418, 300, 122, 1);
        g.setColour (Sx::dim);
        for (int i = 0; i < 6; ++i) g.drawVerticalLine (372 + i * 48, 446.f, 492.f);
        label (g, 740, 334, "fx");
        label (g, 740, 440, "bajo");
        label (g, 740, 494, "botones");
    }
    else
    {
        label (g, 790, 230, "lfo");
        label (g, 26, 334, "osc 1");
        label (g, 26, 404, "osc 2");
        label (g, 700, 334, "filtro");
        label (g, 700, 470, "env vol");
        label (g, 880, 470, "env filtro");
        g.setFont (monoFont (9.f));
        g.setColour (Sx::dim);
        const char* adsrL[4] = { "a", "d", "s", "r" };
        for (int i = 0; i < 4; ++i)
        {
            g.drawText (adsrL[i], 700 + i * 24, 532, 14, 10, juce::Justification::centred);
            g.drawText (adsrL[i], 880 + i * 24, 532, 14, 10, juce::Justification::centred);
        }
    }
}

void OhRightChordsEditor::resized()
{
    tabTocar.setBounds (300, 22, tabTocar.idealWidth(), 24);
    tabSinte.setBounds (300 + tabTocar.idealWidth() + 6, 22, tabSinte.idealWidth(), 24);
    soundDot.setBounds (850, 24, 80, 20);
    midiDot.setBounds (946, 24, 100, 20);
    presets.setBounds (26, 80, 196, 246);

    auto dial = [] (Dial& d, int cx, int cy, int size) { d.setBounds (cx - size / 2, cy - size / 2, size, size + 16); };

    // ---- tocar
    chordScreen.setBounds (240, 76, 520, 224);
    dial (voicing, 812, 250, 48); dial (transpose, 868, 250, 48); dial (octave, 924, 250, 48); dial (volume, 980, 250, 48);
    keyOnBtn.setBounds (790, 300, keyOnBtn.idealWidth(), 22);
    keyRoot.setBounds (keyOnBtn.getRight() + 6, 300, keyRoot.idealWidth(), 22);
    scale.setBounds (keyRoot.getRight() + 4, 300, scale.idealWidth(), 22);

    secretBtn.setBounds (330 - secretBtn.idealWidth(), 330, secretBtn.idealWidth(), 18);
    zoneBtn.setBounds (secretBtn.getX() - 4 - zoneBtn.idealWidth(), 330, zoneBtn.idealWidth(), 18);
    for (int i = 0; i < 4; ++i)
    {
        pads[(size_t) i]->setBounds (64 + i * 74 - 28, 386 - 28, 56, 56);
        pads[(size_t) i + 4]->setBounds (64 + i * 74 - 28, 478 - 28, 56, 56);
    }

    styleRow.setBounds (370, 352, styleRow.idealWidth(), 22);
    twoOct.setBounds (styleRow.getRight() + 10, 352, twoOct.idealWidth(), 22);
    rateRow.gap = 4;
    rateRow.setBounds (374, 432, rateRow.idealWidth(), 62);
    patternRow.setBounds (374, 510, patternRow.idealWidth(), 20);
    dial (speed, 700, 462, 44);

    const int fxY = 384;
    Dial* fx[7] = { &chorus, &delay, &repeat, &reverb, &tone, &attack, &release };
    for (int i = 0; i < 7; ++i) dial (*fx[i], 762 + i * 46, fxY, 40);
    delayTime.setBounds (1076 - delayTime.idealWidth() - 8, 331, delayTime.idealWidth(), 18);
    bassRow.setBounds (740, 456, bassRow.idealWidth(), 22);
    dial (bassOct, 978, 464, 36); dial (bassVol, 1030, 464, 36);
    playRow.setBounds (740, 510, playRow.idealWidth(), 22);

    // ---- sinte
    synthScreen.setBounds (240, 76, 520, 224);
    lfo.setBounds (790, 246, 120, 32);
    dial (lrate, 950, 262, 36); dial (ldepth, 1006, 262, 36);
    lfoDest.setBounds (790, 294, lfoDest.idealWidth(), 18);
    wave1.gap = 8; wave2.gap = 8;
    wave1.setBounds (26, 350, wave1.idealWidth(), 28);
    wave2.setBounds (26, 420, wave2.idealWidth(), 28);
    Dial* r1[6] = { &o1, &o2, &semi, &fine, &mix, &sub };
    Dial* r2[6] = { &noise, &uni, &det, &fm, &glide, &level };
    for (int i = 0; i < 6; ++i) { dial (*r1[i], 330 + i * 60, 370, 44); dial (*r2[i], 330 + i * 60, 444, 44); }
    monoBtn.setBounds (300, 500, monoBtn.idealWidth(), 22);
    ftype.setBounds (700, 350, ftype.idealWidth(), 22);
    Dial* fl[4] = { &cut, &res, &drive, &fenv };
    for (int i = 0; i < 4; ++i) dial (*fl[i], 726 + i * 64, 412, 48);
    for (int i = 0; i < 4; ++i)
    {
        envSliders[(size_t) i]->setBounds (700 + i * 24, 486, 14, 46);
        envSliders[(size_t) i + 4]->setBounds (880 + i * 24, 486, 14, 46);
    }

    keyboard.setBounds (26, 556, 1048, 144);
    keyboard.setKeyWidth (1048.f / 36.f);
    texture = {};
}
