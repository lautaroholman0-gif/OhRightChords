#include "PluginEditor.h"
#include "BinaryData.h"
#include <set>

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

juce::Font monoFont (float h, bool bold) { return juce::Font (juce::FontOptions (typeface (bold ? 1 : 0)).withHeight (h <= 11.f ? h + 1.f : h)); }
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
    setColour (juce::PopupMenu::backgroundColourId, Sx::bg);
    setColour (juce::PopupMenu::textColourId, Sx::text);
    setColour (juce::PopupMenu::headerTextColourId, Sx::dim);
    setColour (juce::TextEditor::textColourId, Sx::text);
    setColour (juce::TextEditor::backgroundColourId, Sx::bg);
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
    g.fillAll (Sx::bg);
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
    g.setColour (juce::Colours::white);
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
                case 4: v = ph < 0.25f ? 1.f : -1.f; break;
                default: v = std::exp (-3.f * t) * std::sin (t * 10.f * juce::MathConstants<float>::pi); break;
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
void PadButton::mouseDown (const juce::MouseEvent& e)
{
    juce::Button::mouseDown (e);
    if (learning) { if (onLearnClick) onLearnClick (index); return; }
    if (onHold) onHold (index, true);
}

void PadButton::mouseUp (const juce::MouseEvent& e)
{
    juce::Button::mouseUp (e);
    if (! learning && onHold) onHold (index, false);
}

void PadButton::paintButton (juce::Graphics& g, bool over, bool)
{
    auto b = getLocalBounds().toFloat();
    auto keyArea = b.removeFromBottom (16.f);
    const auto c = b.getCentre();
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 5.f;
    const float alpha = dimmed && ! zoneHeld ? 0.35f : 1.f;
    const bool on = zoneHeld;               // solo mientras está apretado
    if (on)
    {
        g.setColour (Sx::lime);
        g.fillEllipse (c.x - r + 3.f, c.y - r + 3.f, (r - 3.f) * 2.f, (r - 3.f) * 2.f);
    }
    else if (over)
    {
        g.setColour (Sx::limeFill.withAlpha (0.45f));
        g.fillEllipse (c.x - r + 3.f, c.y - r + 3.f, (r - 3.f) * 2.f, (r - 3.f) * 2.f);
    }
    dottedRing (g, c, r, 36, 2.f, Sx::line.withAlpha (alpha));
    if (hint && ! on)
    {
        g.setColour (Sx::lime);
        g.drawEllipse (c.x - r - 4.f, c.y - r - 4.f, (r + 4.f) * 2.f, (r + 4.f) * 2.f, 1.6f);
    }
    if (lit && ! on) // memoria (si está prendida en ajustes): un punto chico, no el botón entero
    {
        g.setColour (Sx::lime);
        g.fillEllipse (c.x - 3.f, c.y + r * 0.55f - 3.f, 6.f, 6.f);
    }
    g.setColour ((on ? Sx::dark : Sx::text).withMultipliedAlpha (alpha));
    g.setFont (monoFont (17.f, on));
    g.drawText (getButtonText(), b, juce::Justification::centred);

    g.setFont (monoFont (10.f));
    if (learning)
    {
        g.setColour (learnTarget ? Sx::lime : Sx::dim);
        g.drawText (learnTarget ? U ("toc\xc3\xa1 tu pad o tecla") : "[ " + keyName + " ]", keyArea, juce::Justification::centred);
    }
    else
    {
        g.setColour (Sx::dim);
        g.drawText ("[ " + keyName + " ]", keyArea, juce::Justification::centred);
    }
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
static const char* solfeo[12] = { "do", "do#", "re", "mib", "mi", "fa", "fa#", "sol", "lab", "la", "sib", "si" };

static juce::Colour levelColour (int level)
{
    return level == 0 ? Sx::lime : level == 1 ? Sx::text : Sx::warm;
}

// escribe un acorde (o varios) como archivo MIDI para arrastrar
static juce::File writeMidi (const std::vector<TakeChord>& chords, const juce::String& name)
{
    juce::MidiMessageSequence seq;
    for (auto& c : chords)
        for (int n : c.notes)
        {
            seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), c.start * 960.0);
            seq.addEvent (juce::MidiMessage::noteOff (1, n), (c.start + c.len) * 960.0 - 1.0);
        }
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (960);
    mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OhRightChords");
    dir.createDirectory();
    static int counter = 0;
    auto legal = juce::File::createLegalFileName (name.replace ("#", "sharp").trim());
    if (legal.isEmpty()) legal = "acorde";
    auto f = dir.getChildFile (legal + " " + juce::String (++counter % 1000) + ".mid");
    f.deleteFile();
    juce::FileOutputStream out (f);
    if (out.openedOk()) mf.writeTo (out);
    return f;
}

// lee un .mid arrastrado: acordes (notas que arrancan juntas) con su tiempo en negras
static std::vector<TakeChord> readMidi (const juce::File& f)
{
    std::vector<TakeChord> res;
    juce::FileInputStream in (f);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in)) return res;
    const double tpq = juce::jmax<double> (1, mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960);
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t));
        seq.updateMatchedPairs();
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            auto* ev = seq.getEventPointer (i);
            if (! ev->message.isNoteOn()) continue;
            const double st = ev->message.getTimeStamp() / tpq;
            const double en = ev->noteOffObject != nullptr ? ev->noteOffObject->message.getTimeStamp() / tpq : st + 1.0;
            TakeChord* target = nullptr;
            for (auto& c : res) if (std::abs (c.start - st) < 0.15) target = &c;
            if (target == nullptr) { res.push_back ({}); target = &res.back(); target->start = st; target->len = 0; }
            target->notes.push_back (ev->message.getNoteNumber());
            target->len = juce::jmax (target->len, en - target->start);
        }
    }
    std::sort (res.begin(), res.end(), [] (const TakeChord& a, const TakeChord& b) { return a.start < b.start; });
    for (auto& c : res) std::sort (c.notes.begin(), c.notes.end());
    return res;
}

static bool dragBusy = false;

// arrastre nativo: sirve para soltar en la toma o directo en Ableton
static void startChordDrag (juce::Component* from, const std::vector<int>& notes, const juce::String& name)
{
    if (notes.empty() || dragBusy) return;
    TakeChord c; c.start = 0; c.len = 4; c.notes = notes; c.name = name;
    auto f = writeMidi ({ c }, name);
    dragBusy = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, from,
        [] { juce::MessageManager::callAsync ([] { dragBusy = false; TakeStrip::movingIndex = -1; }); });
}

//==============================================================================
void SuggestionCard::paint (juce::Graphics& g)
{
    if (! valid) return;
    auto b = getLocalBounds().toFloat();
    const auto col = levelColour (sug.level);
    if (selected)
    {
        g.setColour (Sx::limeFill.withAlpha (0.55f));
        g.fillRect (b);
        g.setColour (col);
        g.drawRect (b, 1.f);
    }
    else if (isMouseOver())
    {
        g.setColour (Sx::dim);
        g.drawRect (b, 1.f);
    }
    b.reduce (10.f, 4.f);
    g.setColour (col);
    g.setFont (tallFont (27.f));
    g.drawText (U (sug.name.c_str()), b.removeFromLeft (b.getWidth() * 0.5f), juce::Justification::centredLeft);
    g.setFont (monoFont (11.f, true));
    g.drawText (U (sug.roman.c_str()), b.removeFromTop (b.getHeight() * 0.5f), juce::Justification::bottomRight);
    g.setColour (Sx::dim);
    g.setFont (monoFont (10.f));
    g.drawText (U (sug.how.c_str()), b, juce::Justification::topRight);
}

void SuggestionCard::mouseUp (const juce::MouseEvent& e)
{
    if (valid && ! e.mouseWasDraggedSinceMouseDown() && onPick) onPick (*this);
}

void SuggestionCard::mouseDrag (const juce::MouseEvent& e)
{
    if (valid && e.getDistanceFromDragStart() > 6) startChordDrag (this, notes, U (sug.name.c_str()));
}

//==============================================================================
ChordScreen::ChordScreen (OhRightChordsProcessor& p) : proc (p)
{
    for (auto& c : cards)
    {
        addChildComponent (c);
        c.onPick = [this] (SuggestionCard& card)
        {
            // elegir una sugerencia: pasa a ser el acorde actual y se proponen los que siguen desde ahí
            chosen = card.sug;
            chosenNotes = card.notes;
            hasChosen = true;
            const bool secret = proc.apvts.getRawParameterValue ("secret")->load() > 0.5f;
            guideRoot = chosen.rootPc;
            guideMask = ohr::intervalMask (ohr::typeMaskIntervals (chosen.typeMask, (uint8_t) chosen.ext, secret));
            tracker.addChord (guideRoot, guideMask);
            proc.preview (chosenNotes);
            refreshSuggestions();
            if (onSelect) onSelect (&chosen);
        };
    }
}

const ohr::Suggestion* ChordScreen::selected() const
{
    return hasChosen ? &chosen : nullptr;
}

ohr::KeyGuess ChordScreen::key() const
{
    const auto fixedStr = proc.apvts.state.getProperty ("guideKey").toString();
    if (fixedStr.isNotEmpty())
        return { fixedStr.upToFirstOccurrenceOf (",", false, false).getIntValue(), fixedStr.endsWith ("m") };
    return tracker.guess();
}

juce::Rectangle<int> ChordScreen::fixArea() const { return { getWidth() - 110, 6, 100, 22 }; }

void ChordScreen::resized()
{
    const int x0 = 344, colW = (getWidth() - x0 - 14) / 3;
    for (int col = 0; col < 3; ++col)
        for (int row = 0; row < 3; ++row)
            cards[(size_t) (col * 3 + row)].setBounds (x0 + col * colW, 62 + row * 52, colW - 8, 48);
}

std::vector<int> ChordScreen::notesFor (int rootPc, int mask, int ext) const
{
    auto& a = proc.apvts;
    auto val = [&a] (const char* id) { return (int) a.getRawParameterValue (id)->load(); };
    auto iv = ohr::typeMaskIntervals (mask, (uint8_t) ext, val ("secret") != 0);
    const int base = 48 + rootPc + val ("transpose") + 12 * val ("octave");
    std::vector<int> notes;
    for (int i : iv) notes.push_back (juce::jlimit (0, 127, base + i));
    ohr::applyVoicing (notes, val ("voicing"));
    return notes;
}

void ChordScreen::refreshSuggestions()
{
    const int root = guideRoot;
    const bool secret = proc.apvts.getRawParameterValue ("secret")->load() > 0.5f;
    std::vector<ohr::Suggestion> sugs;
    if (root >= 0) sugs = ohr::suggest (root, guideMask, key(), secret);
    int count[3] = { 0, 0, 0 };
    for (auto& c : cards) c.valid = false;
    for (auto& sg : sugs)
    {
        const int lv = juce::jlimit (0, 2, sg.level);
        if (count[lv] >= 3) continue;
        auto& c = cards[(size_t) (lv * 3 + count[lv]++)];
        c.sug = sg; c.valid = true;
        c.notes = notesFor (sg.rootPc, sg.typeMask, sg.ext);
    }
    selIndex = -1;
    for (auto& c : cards) { c.selected = false; c.setVisible (c.valid); c.repaint(); }
    if (onSelect) onSelect (hasChosen ? &chosen : nullptr);
}

void ChordScreen::tick()
{
    std::vector<int> now;
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    for (int n = 0; n < 128; ++n)
        if (n < 64 ? ((lo >> n) & 1ull) : ((hi >> (n - 64)) & 1ull)) now.push_back (n);
    if (! now.empty()) lastNotes = now;

    const int root = proc.dispRoot.load();
    const uint32_t mask = proc.dispMask.load();
    const auto sig = proc.apvts.state.getProperty ("guideKey").toString() + juce::String (proc.apvts.getRawParameterValue ("secret")->load());
    // un acorde tocado (3 notas o más) manda; una nota sola no cambia la guía
    if (root >= 0 && proc.dispHeld.load() && juce::countNumberOfBits (mask) >= 3 && (root != lastRoot || mask != lastMask))
    {
        lastRoot = root; lastMask = mask;
        guideRoot = root; guideMask = mask; hasChosen = false;
        tracker.addChord (root, mask);
        refreshSuggestions();
    }
    else if (sig != lastSig && guideRoot >= 0) refreshSuggestions();
    lastSig = sig;
    repaint();
}

void ChordScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (! nameArea().contains (e.getMouseDownPosition()) || e.getDistanceFromDragStart() < 6) return;
    if (guideRoot < 0) return;
    startChordDrag (this, hasChosen ? chosenNotes : lastNotes, juce::String (ohr::noteName (guideRoot)) + juce::String (ohr::chordSuffix (guideMask)));
}

void ChordScreen::mouseUp (const juce::MouseEvent& e)
{
    if (e.mouseWasDraggedSinceMouseDown()) return;
    if (keyArea().contains (e.getPosition())) { chooseKey(); return; }
    if (fixArea().contains (e.getPosition()))
    {
        auto& st = proc.apvts.state;
        if (st.getProperty ("guideKey").toString().isNotEmpty()) st.setProperty ("guideKey", "", nullptr);
        else { const auto k = tracker.guess(); st.setProperty ("guideKey", juce::String (k.tonic) + (k.minor ? ",m" : ",M"), nullptr); }
        repaint();
    }
    else if (nameArea().contains (e.getPosition()))
        proc.preview (hasChosen ? chosenNotes : lastNotes);
}

void ChordScreen::chooseKey()
{
    static const char* names[12] = { "do", "do#", "re", "mib", "mi", "fa", "fa#", "sol", "lab", "la", "sib", "si" };
    juce::PopupMenu m;
    const auto cur = proc.apvts.state.getProperty ("guideKey").toString();
    m.addItem (1, U ("autom\xc3\xa1tica (la detecta mientras toc\xc3\xa1s)"), true, cur.isEmpty());
    m.addSectionHeader ("mayor");
    for (int i = 0; i < 12; ++i) m.addItem (100 + i, juce::String (names[i]) + " mayor", true, cur == juce::String (i) + ",M");
    m.addSectionHeader ("menor");
    for (int i = 0; i < 12; ++i) m.addItem (200 + i, juce::String (names[i]) + " menor", true, cur == juce::String (i) + ",m");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (keyArea())),
        [this] (int r)
        {
            if (r == 0) return;
            auto& st = proc.apvts.state;
            if (r == 1) { st.setProperty ("guideKey", "", nullptr); return; }
            const bool minor = r >= 200;
            const int tonic = r % 100;
            st.setProperty ("guideKey", juce::String (tonic) + (minor ? ",m" : ",M"), nullptr);
            // misma tonalidad en ajustes (modo tonalidad)
            const int rootParam = minor ? (tonic + 3) % 12 : tonic;
            if (auto* kr = proc.apvts.getParameter ("keyRoot")) kr->setValueNotifyingHost (kr->convertTo0to1 ((float) tonic));
            if (auto* sc = proc.apvts.getParameter ("scale")) sc->setValueNotifyingHost (sc->convertTo0to1 (minor ? 1.f : 0.f));
            juce::ignoreUnused (rootParam);
        });
}

void ChordScreen::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (Sx::line);
    g.drawRect (b.reduced (0.7f), 1.4f);
    g.setColour (Sx::dim);
    g.drawVerticalLine (330, 12.f, b.getBottom() - 12.f);

    const int root = guideRoot;
    const uint32_t mask = guideMask;
    const bool held = hasChosen || (proc.dispHeld.load() && proc.dispRoot.load() == guideRoot);
    const auto k = key();
    const int spelling = (k.minor ? ohr::keyPrefersFlats ((k.tonic + 3) % 12, 0) : ohr::keyPrefersFlats (k.tonic, 0)) ? 2 : 1;

    g.setFont (monoFont (11.f));
    g.setColour (Sx::dim);
    g.drawText (hasChosen ? U ("elegido  (manten\xc3\xa9 los botones marcados y toc\xc3\xa1 la tecla)") : juce::String ("sonando"), 14, 8, 316, 18, juce::Justification::centredLeft);

    if (root < 0)
    {
        g.setColour (Sx::text);
        g.setFont (monoFont (14.f));
        g.drawFittedText (U ("mant\xc3\xa9n\xc3\xa9 un bot\xc3\xb3n de tipo\ny toc\xc3\xa1 una tecla"), 16, 70, 300, 60, juce::Justification::centredLeft, 2);
    }
    else
    {
        const juce::String rootName (ohr::noteName (root, spelling));
        const juce::String suffix (ohr::chordSuffix (mask));
        // grande: la nota (y la m de menor); el resto, chiquito arriba
        const int split = (suffix.startsWith ("m") && ! suffix.startsWith ("maj")) ? 1 : 0;
        const auto bigPart = rootName + suffix.substring (0, split);
        const auto supPart = suffix.substring (split);
        float size = 124.f;
        while (size > 56.f && textWidth (tallFont (size), bigPart) + textWidth (tallFont (size * 0.5f), supPart) > 300.f) size -= 4.f;
        g.setColour (held ? Sx::lime : Sx::lime.withAlpha (0.45f));
        g.setFont (tallFont (size));
        g.drawSingleLineText (bigPart, 16, 140);
        if (supPart.isNotEmpty())
        {
            g.setFont (tallFont (size * 0.5f));
            g.drawSingleLineText (supPart, 20 + (int) textWidth (tallFont (size), bigPart), 140 - (int) (size * 0.55f));
        }
        std::vector<std::pair<juce::String, juce::String>> tones;
        for (int i = 0; i < 24; ++i)
            if ((mask >> i) & 1u) tones.push_back ({ juce::String (ohr::noteName (root + i, spelling)), intervalName (i) });
        for (size_t i = 0; i < tones.size() && i < 7; ++i)
        {
            const float x = 18.f + (float) i * 42.f;
            g.setColour (Sx::text);
            g.setFont (monoFont (15.f, true));
            g.drawText (tones[i].first, juce::Rectangle<float> (x, 150.f, 42.f, 20.f), juce::Justification::centredLeft);
            g.setColour (Sx::dim);
            g.setFont (monoFont (11.f));
            g.drawText (tones[i].second, juce::Rectangle<float> (x, 172.f, 42.f, 16.f), juce::Justification::centredLeft);
        }
        g.setFont (monoFont (10.f));
        g.setColour (Sx::dim);
        g.drawText (U ("arrastr\xc3\xa1 el acorde a la toma o a ableton"), 14, getHeight() - 26, 316, 16, juce::Justification::centredLeft);
    }

    // tonalidad y guía
    const bool fixed = proc.apvts.state.getProperty ("guideKey").toString().isNotEmpty();
    const juce::String keyStr = juce::String (solfeo[k.tonic]) + (k.minor ? " menor" : " mayor");
    g.setFont (monoFont (11.f));
    g.setColour (Sx::dim);
    g.drawText (fixed ? "tonalidad elegida" : "tonalidad detectada", 344, 8, 160, 18, juce::Justification::centredLeft);
    g.setColour (Sx::text);
    g.setFont (monoFont (13.f, true));
    const juce::String shown = (tracker.hasData() || fixed ? keyStr : juce::String ("elegir")) + "  v";
    g.drawText ("[ " + shown + " ]", 494, 8, 220, 18, juce::Justification::centredLeft);
    g.setFont (monoFont (12.f));
    g.setColour (fixed ? Sx::lime : Sx::text);
    g.drawText (fixed ? "[ soltar ]" : "[ fijar ]", fixArea(), juce::Justification::centredRight);

    const int x0 = 344, colW = (getWidth() - x0 - 14) / 3;
    const char* heads[3] = { "seguro", "con color", "sorpresa" };
    g.setFont (monoFont (11.f));
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (levelColour (i).withAlpha (0.8f));
        g.drawText (heads[i], x0 + i * colW + 10, 38, colW, 16, juce::Justification::centredLeft);
    }
    if (root < 0)
    {
        g.setColour (Sx::dim);
        g.setFont (monoFont (12.f));
        g.drawText (U ("ac\xc3\xa1 aparece qu\xc3\xa9 puede seguir"), x0 + 10, 100, 400, 20, juce::Justification::centredLeft);
    }
}

//==============================================================================
TakeStrip::TakeStrip (OhRightChordsProcessor& p) : proc (p)
{
    for (auto* b : { &recBtn, &clearBtn, &exportBtn, &moodBtn, &barsBtn, &rollBtn, &varyBtn, &undoBtn, &playBtn, &loopBtn }) addAndMakeVisible (b);
    loopBtn.setClickingTogglesState (true);
    loopBtn.onClick = [this]
    {
        proc.loopOn = loopBtn.getToggleState();
        proc.loopBars = barCount;
        if (proc.loopOn.load() && proc.playBeatOut.load() < 0) play();   // como el Orchid: loop y a tocar encima
        if (! proc.loopOn.load() && proc.playBeatOut.load() >= 0) { proc.playWanted = false; ++proc.playCmd; }
    };
    mood = juce::jlimit (0, (int) ohr::moods().size() - 1, (int) proc.apvts.state.getProperty ("mood", 0));
    barCount = juce::jlimit (1, 8, (int) proc.apvts.state.getProperty ("bars", 4));
    proc.loopBars = barCount;
    moodBtn.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("mood del dado");
        for (int i = 0; i < (int) ohr::moods().size(); ++i) m.addItem (i + 1, U (ohr::moods()[(size_t) i].label), true, i == mood);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&moodBtn), [this] (int r)
        {
            if (r <= 0) return;
            mood = r - 1;
            proc.apvts.state.setProperty ("mood", mood, nullptr);
            refreshLabels();
        });
    };
    barsBtn.onClick = [this]
    {
        barCount = barCount == 1 ? 2 : barCount == 2 ? 4 : barCount == 4 ? 8 : 1;
        proc.loopBars = barCount;
        proc.apvts.state.setProperty ("bars", barCount, nullptr); refreshLabels();
    };
    rollBtn.onClick = [this] { roll(); };
    varyBtn.onClick = [this] { vary(); };
    undoBtn.onClick = [this] { if (undo.empty()) return; proc.setTake (undo); undo.clear(); refreshLabels(); play(); };
    playBtn.onClick = [this]
    {
        proc.playWanted = proc.playBeatOut.load() < 0;
        ++proc.playCmd;
    };
    refreshLabels();
    recBtn.setClickingTogglesState (true);
    recBtn.onClick = [this]
    {
        if (recBtn.getToggleState()) { undo = view; refreshLabels(); } // deshacer saca lo que grabes en esta pasada
        proc.recArmed = recBtn.getToggleState();
        repaint();
    };
    clearBtn.onClick = [this] { proc.takeClear(); };
    exportBtn.addMouseListener (this, false);
}

void TakeStrip::refreshLabels()
{
    moodBtn.setButtonText (U ("mood: ") + U (ohr::moods()[(size_t) mood].label) + " v");
    barsBtn.setButtonText (juce::String (barCount) + (barCount == 1 ? U (" comp\xc3\xa1s") : " compases"));
    undoBtn.setEnabled (! undo.empty());
    resized();
    repaint();
}

std::vector<ohr::GenChord> TakeStrip::toGen() const
{
    std::vector<ohr::GenChord> g;
    for (auto& c : view)
    {
        ohr::GenChord x;
        x.start = c.start; x.len = c.len; x.notes = c.notes; x.name = c.name.toStdString(); x.locked = c.locked;
        if (c.rootPc >= 0) { x.rootPc = c.rootPc; x.mask = c.mask; x.ext = c.ext; }
        else if (! c.notes.empty())
        {
            uint32_t im = 0; const int r = c.notes.front();
            for (int n : c.notes) im |= 1u << ((n - r) % 24);
            x.rootPc = r % 12;
            ohr::fromIntervalMask (im, x.mask, x.ext);
        }
        g.push_back (x);
    }
    return g;
}

void TakeStrip::fromGen (const std::vector<ohr::GenChord>& g)
{
    std::vector<TakeChord> t;
    for (auto& x : g)
    {
        TakeChord c;
        c.start = x.start; c.len = x.len; c.notes = x.notes; c.name = U (x.name.c_str()); c.locked = x.locked;
        c.rootPc = x.rootPc; c.mask = x.mask; c.ext = x.ext;
        t.push_back (c);
    }
    proc.setTake (t);
}

void TakeStrip::roll()
{
    if (! view.empty()) undo = view;
    fromGen (inspirer.roll (mood, barCount, getKey ? getKey() : ohr::KeyGuess {}, toGen()));
    refreshLabels();
    play();
}

void TakeStrip::vary()
{
    if (view.empty()) { roll(); return; }
    undo = view;
    fromGen (inspirer.vary (toGen(), getKey ? getKey() : ohr::KeyGuess {}, mood));
    refreshLabels();
    play();
}

void TakeStrip::play()
{
    proc.playWanted = true;
    ++proc.playCmd;
}

juce::Rectangle<float> TakeStrip::lockArea (const TakeChord& c) const
{
    const auto l = lane();
    const double beats = bars() * 4.0;
    const float x1 = l.getX() + l.getWidth() * (float) ((c.start + c.len) / beats);
    return { x1 - 58.f, l.getY() + 20.f, 52.f, 16.f };
}

void TakeStrip::resized()
{
    int x = 50;
    for (auto* b : { &moodBtn, &barsBtn, &rollBtn, &varyBtn, &undoBtn, &playBtn, &loopBtn })
    {
        b->setBounds (x, 2, b->idealWidth(), 22);
        x += b->idealWidth() + 8;
    }
    exportBtn.setBounds (getWidth() - exportBtn.idealWidth(), 2, exportBtn.idealWidth(), 22);
    clearBtn.setBounds (exportBtn.getX() - 10 - clearBtn.idealWidth(), 2, clearBtn.idealWidth(), 22);
    recBtn.setBounds (clearBtn.getX() - 10 - recBtn.idealWidth(), 2, recBtn.idealWidth(), 22);
}

double TakeStrip::bars() const
{
    double end = 0;
    for (auto& c : view) end = juce::jmax (end, c.start + c.len);
    if (proc.loopOn.load()) return juce::jmax ((double) barCount, std::ceil ((end - 0.01) / 4.0));
    return juce::jmax (4.0, std::ceil ((end - 0.01) / 4.0) + (dropBeat >= 0 || proc.recArmed.load() ? 1.0 : 0.0));
}

double TakeStrip::beatAt (float x) const
{
    const auto l = lane();
    return juce::jlimit (0.0, bars() * 4.0, (double) ((x - l.getX()) / l.getWidth()) * bars() * 4.0);
}

int TakeStrip::chordAt (juce::Point<int> p) const
{
    const auto l = lane();
    if (! l.contains (p.toFloat())) return -1;
    const double beat = beatAt ((float) p.x);
    for (int i = 0; i < (int) view.size(); ++i)
        if (beat >= view[(size_t) i].start && beat < view[(size_t) i].start + view[(size_t) i].len) return i;
    return -1;
}

void TakeStrip::tick()
{
    if (proc.takeVersion.load() != lastVersion)
    {
        lastVersion = proc.takeVersion.load();
        const juce::ScopedLock sl (proc.takeLock);
        view = proc.take;
        repaint();
    }
    if (recBtn.getToggleState() != proc.recArmed.load()) recBtn.setToggleState (proc.recArmed.load(), juce::dontSendNotification);
    if (loopBtn.getToggleState() != proc.loopOn.load()) loopBtn.setToggleState (proc.loopOn.load(), juce::dontSendNotification);
    const bool playing = proc.playBeatOut.load() >= 0;
    const auto want = playing ? U ("\xe2\x96\xa0 parar") : U ("\xe2\x96\xb6 escuchar");
    if (playBtn.getButtonText() != want) { playBtn.setButtonText (want); resized(); }
    if (proc.recArmed.load() || playing) repaint();
}

void TakeStrip::paint (juce::Graphics& g)
{
    g.setFont (monoFont (11.f));
    g.setColour (Sx::dim);
    g.drawText ("toma", 0, 4, 60, 18, juce::Justification::centredLeft);
    const int nb = (int) bars();
    const auto l = lane();
    if (proc.recArmed.load())
    {
        const bool blink = (juce::Time::getMillisecondCounter() / 400) % 2 == 0;
        g.setColour (Sx::warm.withAlpha (blink ? 1.f : 0.4f));
        g.setFont (monoFont (10.f));
        g.drawText (proc.hostBeat.load() >= 0 ? U ("grabando con ableton") : U ("grabando: dale play en ableton para ir a tiempo"),
                    l.withTrimmedRight (8.f).toNearestInt().removeFromTop (14), juce::Justification::centredRight);
    }
    g.setColour (Sx::line);
    g.drawRect (l, 1.f);
    const double beats = bars() * 4.0;
    for (int i = 1; i < (int) beats; ++i)
    {
        const float x = l.getX() + l.getWidth() * (float) (i / beats);
        g.setColour (i % 4 == 0 ? Sx::dim : Sx::dim.withAlpha (0.35f));
        g.drawVerticalLine ((int) x, l.getY() + (i % 4 == 0 ? 0.f : l.getHeight() - 8.f), l.getBottom());
    }
    g.setFont (monoFont (9.f));
    g.setColour (Sx::dim);
    for (int bar = 0; bar < nb; ++bar)
        g.drawText (juce::String (bar + 1), (int) (l.getX() + l.getWidth() * (float) (bar * 4 / beats)) + 4, (int) l.getY() + 2, 30, 12, juce::Justification::centredLeft);

    for (auto& c : view)
    {
        const float x0 = l.getX() + l.getWidth() * (float) (c.start / beats), x1 = l.getX() + l.getWidth() * (float) ((c.start + c.len) / beats);
        auto r = juce::Rectangle<float> (x0 + 1.f, l.getY() + 16.f, juce::jmax (3.f, x1 - x0 - 2.f), l.getHeight() - 20.f);
        g.setColour (Sx::limeFill);
        g.fillRect (r);
        g.setColour (Sx::lime);
        g.drawRect (r, 1.f);
        // las notas como rayitas
        if (! c.notes.empty())
        {
            const int lo = c.notes.front(), hi = juce::jmax (lo + 12, c.notes.back());
            for (int n : c.notes)
            {
                const float y = r.getBottom() - 4.f - (r.getHeight() - 40.f) * (float) (n - lo) / (float) (hi - lo);
                g.fillRect (r.getX() + 3.f, y, r.getWidth() - 6.f, 2.f);
            }
        }
        g.setFont (tallFont (20.f));
        g.drawText (c.name, r.reduced (5.f, 2.f), juce::Justification::topLeft, true);
        if (r.getWidth() > 120.f || c.locked)
        {
            const auto la = lockArea (c);
            g.setFont (monoFont (10.f, c.locked));
            if (c.locked) { g.setColour (Sx::lime); g.fillRect (la); g.setColour (Sx::dark); }
            else g.setColour (Sx::dim);
            g.drawText (c.locked ? "fijo" : "[ fijar ]", la, juce::Justification::centred);
        }
        if (c.locked) { g.setColour (Sx::lime); g.drawRect (r.expanded (2.f), 1.f); }
    }
    const double pb = proc.playBeatOut.load();
    if (pb >= 0)
    {
        const float x = l.getX() + l.getWidth() * (float) (pb / beats);
        g.setColour (Sx::text);
        g.fillRect (x - 0.75f, l.getY(), 1.5f, l.getHeight());
    }

    if (dropBeat >= 0)
    {
        const float x = l.getX() + l.getWidth() * (float) (dropBeat / beats);
        g.setColour (Sx::lime);
        g.fillRect (x - 1.f, l.getY(), 2.f, l.getHeight());
    }
    if (view.empty() && dropBeat < 0)
    {
        g.setColour (Sx::dim);
        g.setFont (monoFont (12.f));
        g.drawText (U ("tir\xc3\xa1 el dado para arrancar, prend\xc3\xa9 \xe2\x97\x8f grabar y toc\xc3\xa1, o arrastr\xc3\xa1 ac\xc3\xa1 un acorde"), l.reduced (14.f, 0.f).toNearestInt(), juce::Justification::centred);
    }
}

void TakeStrip::mouseUp (const juce::MouseEvent& e)
{
    if (e.eventComponent != this || e.mouseWasDraggedSinceMouseDown()) return;
    const int i = chordAt (e.getPosition());
    if (i < 0) return;
    if (e.mods.isPopupMenu()) { proc.takeRemove (i); return; }
    if (lockArea (view[(size_t) i]).contains (e.position))
    {
        auto t = view;
        t[(size_t) i].locked = ! t[(size_t) i].locked;
        proc.setTake (t);
        return;
    }
    proc.preview (view[(size_t) i].notes);
}

void TakeStrip::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.eventComponent != this) return;
    const int i = chordAt (e.getPosition());
    if (i >= 0) proc.takeRemove (i);
}

void TakeStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 6) return;
    if (e.eventComponent == &exportBtn)
    {
        if (dragBusy || view.empty()) return;
        auto f = writeMidi (view, "Toma OhRightChords");
        dragBusy = true;
        movingIndex = -2; // la toma entera: soltarla sobre sí misma no hace nada
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this,
            [] { juce::MessageManager::callAsync ([] { dragBusy = false; TakeStrip::movingIndex = -1; }); });
        return;
    }
    if (e.eventComponent != this) return;
    const int i = chordAt (e.getMouseDownPosition());
    if (i < 0 || dragBusy) return;
    movingIndex = i;
    startChordDrag (this, view[(size_t) i].notes, view[(size_t) i].name);
}

int TakeStrip::movingIndex = -1;

bool TakeStrip::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files) if (f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi")) return true;
    return false;
}

void TakeStrip::fileDragMove (const juce::StringArray&, int x, int)
{
    if (movingIndex == -2) return;
    dropBeat = std::floor (beatAt ((float) x));
    repaint();
}

void TakeStrip::filesDropped (const juce::StringArray& files, int x, int)
{
    dropBeat = -1;
    repaint();
    if (movingIndex == -2) return;
    double start = std::floor (beatAt ((float) x));
    for (auto& path : files)
    {
        juce::File f (path);
        auto chords = readMidi (f);
        if (chords.empty()) continue;
        if (movingIndex >= 0 && movingIndex < (int) view.size() && chords.size() == 1)
        {
            // mover un bloque de la toma
            auto c = view[(size_t) movingIndex];
            proc.takeRemove (movingIndex);
            movingIndex = -1;
            c.start = start;
            proc.takeAdd (c);
            return;
        }
        auto name = f.getFileNameWithoutExtension().replace ("sharp", "#");
        name = name.upToLastOccurrenceOf (" ", false, false).isNotEmpty() && name.fromLastOccurrenceOf (" ", false, false).containsOnly ("0123456789")
                   ? name.upToLastOccurrenceOf (" ", false, false) : name;
        const double first = chords.front().start;
        double end = start;
        for (auto c : chords)
        {
            c.start = start + (c.start - first);
            if (c.name.isEmpty())
            {
                // nombre del acorde a partir de sus notas
                uint32_t m = 0; const int root = c.notes.front();
                for (int n : c.notes) m |= 1u << ((n - root) % 24);
                c.name = chords.size() == 1 ? name : juce::String (ohr::noteName (root % 12)) + juce::String (ohr::chordSuffix (m));
            }
            if (chords.size() == 1)
            {
                double next = 1e9;
                for (auto& v : view) if (v.start > c.start + 0.01) next = juce::jmin (next, v.start);
                c.len = juce::jmin (c.len, next - c.start);
            }
            end = juce::jmax (end, c.start + c.len);
            proc.takeAdd (c);
        }
        start = std::ceil (end - 0.01);
        if (chords.size() == 1) proc.preview (chords.front().notes);
    }
}

bool TakeStrip::isInterestedInDragSource (const SourceDetails& d)
{
    const auto s = d.description.toString();
    return s.startsWith ("chord|") || s.startsWith ("take|");
}

void TakeStrip::itemDragMove (const SourceDetails& d)
{
    dropBeat = std::floor (beatAt ((float) d.localPosition.x));
    repaint();
}

void TakeStrip::itemDropped (const SourceDetails& d)
{
    const auto s = d.description.toString();
    const double start = std::floor (beatAt ((float) d.localPosition.x));
    dropBeat = -1;
    TakeChord c;
    if (s.startsWith ("take|"))
    {
        const int i = s.fromFirstOccurrenceOf ("|", false, false).getIntValue();
        if (i < 0 || i >= (int) view.size()) return;
        c = view[(size_t) i];
        proc.takeRemove (i);
    }
    else
    {
        auto parts = juce::StringArray::fromTokens (s, "|", "");
        if (parts.size() < 3) return;
        for (auto& t : juce::StringArray::fromTokens (parts[1], ",", "")) c.notes.push_back (t.getIntValue());
        c.name = parts[2];
        // dura hasta el próximo acorde, máximo un compás
        double next = 1e9;
        for (auto& v : view) if (v.start > start + 0.01) next = juce::jmin (next, v.start);
        c.len = juce::jmin (4.0, next - start);
    }
    c.start = start;
    proc.takeAdd (c);
    proc.preview (c.notes);
}

//==============================================================================
PresetNav::PresetNav (OhRightChordsProcessor& p) : proc (p)
{
    addAndMakeVisible (prev); addAndMakeVisible (next);
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (1); };
}

void PresetNav::resized()
{
    prev.setBounds (0, 0, prev.idealWidth(), getHeight());
    next.setBounds (getWidth() - next.idealWidth(), 0, next.idealWidth(), getHeight());
}

void PresetNav::step (int dir)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + dir + n) % n);
    repaint();
}

void PresetNav::paint (juce::Graphics& g)
{
    auto name = proc.apvts.state.getProperty ("presetName").toString();
    if (name.isEmpty()) name = proc.getProgramName (proc.getCurrentProgram());
    g.setColour (Sx::text);
    g.setFont (monoFont (13.f, true));
    g.drawText (name.toLowerCase(), getLocalBounds().reduced (prev.getWidth() + 6, 0), juce::Justification::centred, true);
}

void PresetNav::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().reduced (prev.getWidth() + 6, 0).contains (e.getPosition())) return;
    // un submenú por categoría
    juce::PopupMenu m;
    juce::StringArray groups;
    for (int i = 0; i < proc.getNumPrograms(); ++i) groups.addIfNotAlreadyThere (U (ohr::patches()[(size_t) i].group));
    for (auto& gname : groups)
    {
        juce::PopupMenu sub;
        bool hasCurrent = false;
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            const auto& pt = ohr::patches()[(size_t) i];
            if (U (pt.group) != gname) continue;
            sub.addItem (i + 1, U (pt.name).toLowerCase(), true, i == proc.getCurrentProgram());
            hasCurrent = hasCurrent || i == proc.getCurrentProgram();
        }
        m.addSubMenu (gname.toLowerCase() + "  (" + juce::String (sub.getNumItems()) + ")", sub, true, nullptr, hasCurrent);
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r)
    {
        if (r > 0) { proc.setCurrentProgram (r - 1); repaint(); }
    });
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
          && [this, n] { for (auto& m : proc.noteMap) if (m.load() == n) return true; return false; }();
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
    for (int i = 0; i < 8; ++i) if (proc.noteMap[(size_t) i].load() == note) zi = i;
    drawDot (note, g, area);
    g.setFont (monoFont (9.f));
    g.setColour (down ? Sx::dark : Sx::dim);
    if (zone && zi >= 0) g.drawText (labels[zi], area.removeFromBottom (18.f), juce::Justification::centred);
    else if (note % 12 == 0) g.drawText ("c" + juce::String (note / 12 - 2), area.removeFromBottom (18.f), juce::Justification::centred);
}

void SchemKeyboard::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool over, juce::Colour)
{
    const bool zone = inZone (note);
    g.setColour ((lit (note) && ! zone) || down ? Sx::lime : (over ? Sx::limeFill.darker (0.6f) : Sx::keyBlack));
    g.fillRect (area);
    g.setColour (Sx::line);
    g.drawRect (area, 1.f);
    drawDot (note, g, area);
}

void SchemKeyboard::drawDot (int note, juce::Graphics& g, juce::Rectangle<float> area)
{
    for (auto& d : dots)
        if (d.first == note)
        {
            const float r = juce::jmin (9.f, area.getWidth() * 0.32f);
            const auto c = juce::Point<float> (area.getCentreX(), area.getBottom() - (juce::MidiMessage::isMidiNoteBlack (note) ? 12.f : 30.f));
            g.setColour (d.second);
            g.fillEllipse (c.x - r * 0.5f, c.y - r * 0.5f, r, r);
            return;
        }
}

//==============================================================================
OhRightChordsEditor::OhRightChordsEditor (OhRightChordsProcessor& p)
    : AudioProcessorEditor (&p), soundSel (p.apvts, "preset", 12.f), proc (p), presetNav (p), takeStrip (p), presets (p), chordScreen (p), synthScreen (p),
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
      wave1 (p.apvts, "s_w1", { "sierra", "cuadrada", "seno", "triangulo", "pulso", "cuerda" }, 12.f, Bracket::Wave),
      wave2 (p.apvts, "s_w2", { "sierra", "cuadrada", "seno", "triangulo", "pulso", "cuerda" }, 12.f, Bracket::Wave),
      ftype (p.apvts, "s_ftype", { "lp", "hp", "bp" }, 12.f),
      lfoDest (p.apvts, "s_ltgt", { "afin", "filtro", "vol" }, 10.f),
      o1 (p.apvts, "s_o1", "oct 1"), o2 (p.apvts, "s_o2", "oct 2"), semi (p.apvts, "s_semi", "semi"), fine (p.apvts, "s_fine", "fino"),
      mix (p.apvts, "s_mix", "mezcla"), sub (p.apvts, "s_sub", "sub"), noise (p.apvts, "s_noise", "ruido"),
      uni (p.apvts, "s_uni", "unison"), det (p.apvts, "s_det", "detune"), fm (p.apvts, "s_fm", "fm"),
      glide (p.apvts, "s_glide", "glide"), level (p.apvts, "s_level", "nivel"),
      cut (p.apvts, "s_cut", "corte"), res (p.apvts, "s_res", "reso"), drive (p.apvts, "s_drive", "drive"), fenv (p.apvts, "s_fenv", "env"),
      lrate (p.apvts, "s_lrate", "veloc"), ldepth (p.apvts, "s_ldepth", "cant"),
      wowD (p.apvts, "s_wow", "cinta"), crushD (p.apvts, "s_crush", "lo-fi"), penvD (p.apvts, "s_penv", "env af"),
      pdecD (p.apvts, "s_pdec", "dec af"), kdecD (p.apvts, "s_kdec", "cuerda"),
      lfo (p), keyboard (p)
{
    setLookAndFeel (&lnf);
    delayTime.prefix = "delay";
    soundSel.prefix = "sonido";

    // cabecera
    for (auto* t : { &tabTocar, &tabSinte }) { t->setClickingTogglesState (true); t->setRadioGroupId (91); }
    tabTocar.onClick = [this] { showPage (1); };
    tabSinte.onClick = [this] { showPage (2); };
    settingsBtn.onClick = [this] { showPage (1); };
    backBtn.onClick = [this] { showPage (0); };

    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sound", soundDot));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "midiOut", midiDot));
    for (juce::Component* c : { (juce::Component*) &soundDot, (juce::Component*) &midiDot, (juce::Component*) &keyboard })
        addAndMakeVisible (c);

    // ---- página principal: pantalla, botones de mantener, toma
    const char* names[8] = { "dim", "min", "maj", "sus", "6", "m7", "M7", "9" };
    for (int i = 0; i < 8; ++i)
    {
        auto pad = std::make_unique<PadButton> (names[i], i);
        pad->onHold = [this] (int idx, bool down)
        {
            int& m = idx < 4 ? uiMask : uiExt;
            const int bit = 1 << (idx < 4 ? idx : idx - 4);
            m = down ? (m | bit) : (m & ~bit);
            proc.uiHeldMask = uiMask;
            proc.uiHeldExt = uiExt;
        };
        pad->onLearnClick = [this] (int idx) { proc.learnTarget = idx; updateKeyNames(); };
        pages[0].push_back (pad.get());
        pads[(size_t) i] = std::move (pad);
    }
    learnBtn.setClickingTogglesState (true);
    learnBtn.onClick = [this]
    {
        learning = learnBtn.getToggleState();
        proc.learnTarget = learning ? 0 : -1;
        if (learning && proc.apvts.getRawParameterValue ("zone")->load() < 0.5f)
            if (auto* z = proc.apvts.getParameter ("zone")) z->setValueNotifyingHost (1.f);
        updateKeyNames();
    };
    chordScreen.onSelect = [this] (const ohr::Suggestion* sg) { applyHints (sg); };
    takeStrip.getKey = [this] { return chordScreen.key(); };
    pages[0].insert (pages[0].end(), { &chordScreen, &learnBtn, &takeStrip, &presetNav, &soundSel, &settingsBtn, &viewBtn });
    // vista simple (como el Orchid): 8 botones, una octava, voicing y loop
    octaveKb = std::make_unique<SchemKeyboard> (p);
    octaveKb->setAvailableRange (60, 71);
    octaveKb->setScrollButtonsVisible (false);
    octaveKb->setOctaveForMiddleC (3);
    octaveKb->setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    octaveKb->setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colours::transparentBlack);
    octaveKb->setColour (juce::MidiKeyboardComponent::whiteNoteColourId, Sx::bg);
    octaveKb->setColour (juce::MidiKeyboardComponent::blackNoteColourId, Sx::keyBlack);
    octaveKb->setWantsKeyboardFocus (false);
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "fixreg", regDot));
    for (auto& pd : pads) pages[3].push_back (pd.get());
    pages[3].insert (pages[3].end(), { octaveKb.get(), &voicing, &octave, &regDot, &takeStrip, &presetNav, &soundSel, &settingsBtn, &viewBtn, &learnBtn });
    viewBtn.onClick = [this] { showPage (page == 3 ? 0 : 3); proc.apvts.state.setProperty ("view", page, nullptr); };

    // ---- ajustes de toque
    for (auto* b : { &zoneBtn, &secretBtn, &keyOnBtn, &monoBtn, &latchBtn }) b->setClickingTogglesState (true);
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "zone", zoneBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "secret", secretBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "latch", latchBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "keyOn", keyOnBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "s_mono", monoBtn));
    zoneBtn.onClick = [this] { keyboard.repaint(); };
    twoOct.setClickingTogglesState (true);
    styleRow.onChange = [this] { syncStyle(); };
    twoOct.onClick = [this] { syncStyle(); };

    pages[1].insert (pages[1].end(), { &presets, &zoneBtn, &secretBtn, &latchBtn, &keyOnBtn, &keyRoot, &scale, &styleRow, &twoOct,
                                       &rateRow, &patternRow, &speed, &chorus, &delay, &repeat, &reverb, &tone, &attack, &release,
                                       &delayTime, &bassRow, &bassOct, &bassVol, &playRow, &voicing, &transpose, &octave, &volume,
                                       &tabTocar, &tabSinte, &backBtn });

    // ---- sinte
    const char* envIds[8] = { "s_aa", "s_ad", "s_as", "s_ar", "s_fa", "s_fd", "s_fs", "s_fr" };
    for (int i = 0; i < 8; ++i)
    {
        envSliders[(size_t) i] = std::make_unique<juce::Slider> (juce::Slider::LinearVertical, juce::Slider::NoTextBox);
        envAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, envIds[i], *envSliders[(size_t) i]));
        envSliders[(size_t) i]->addMouseListener (&switcher, false);
        pages[2].push_back (envSliders[(size_t) i].get());
    }
    pages[2].insert (pages[2].end(), { &synthScreen, &lfo, &lrate, &ldepth, &lfoDest, &wave1, &wave2, &o1, &o2, &semi, &fine, &mix,
                                       &sub, &noise, &uni, &det, &fm, &glide, &level, &monoBtn, &ftype, &cut, &res, &drive, &fenv,
                                       &wowD, &crushD, &penvD, &pdecD, &kdecD, &tabTocar, &tabSinte, &backBtn });
    std::set<juce::Component*> added;
    for (auto& pg : pages) for (auto* c : pg) if (added.insert (c).second) addChildComponent (c);

    for (Dial* d : { &o1, &o2, &semi, &fine, &mix, &sub, &noise, &uni, &det, &fm, &glide, &level, &cut, &res, &drive, &fenv, &lrate, &ldepth, &wowD, &crushD, &penvD, &pdecD, &kdecD })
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
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, Sx::keyBlack);
    keyboard.setWantsKeyboardFocus (false);

    // todo vive en un lienzo de 1100x728 que se escala (ventana agrandable)
    for (auto* ch : juce::Array<juce::Component*> (getChildren()))
    {
        const bool vis = ch->isVisible();
        content.addChildComponent (ch);
        ch->setVisible (vis);
    }
    content.painter = [this] (juce::Graphics& g) { paintContent (g); };
    addAndMakeVisible (content);
    layoutContent();

    updateKeyNames();
    showPage ((int) proc.apvts.state.getProperty ("view", 0) == 3 ? 3 : 0);
    setResizable (true, true);
    setResizeLimits (880, 582, 1980, 1310);
    if (auto* cons = getConstrainer()) cons->setFixedAspectRatio ((double) kW / (double) kH);
    const int savedW = (int) proc.apvts.state.getProperty ("uiW", 1320);
    const int w = juce::jlimit (880, 1980, savedW);
    setSize (w, juce::roundToInt (w * (double) kH / (double) kW));
    startTimerHz (30);
}

OhRightChordsEditor::~OhRightChordsEditor()
{
    proc.uiHeldMask = 0; proc.uiHeldExt = 0; proc.learnTarget = -1;
    setLookAndFeel (nullptr);
}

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

static juce::String keyLabel (int note)
{
    if (note < 0) return "-";
    static const char* n[12] = { "c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b" };
    return juce::String (n[note % 12]) + juce::String (note / 12 - 2);
}

void OhRightChordsEditor::updateKeyNames()
{
    const int lt = proc.learnTarget.load();
    if (learning && lt < 0) { learning = false; learnBtn.setToggleState (false, juce::dontSendNotification); }
    for (int i = 0; i < 8; ++i)
    {
        auto& pd = *pads[(size_t) i];
        pd.keyName = proc.ccMap[(size_t) i].load() >= 0 ? "cc " + juce::String (proc.ccMap[(size_t) i].load()) : keyLabel (proc.noteMap[(size_t) i].load());
        pd.learning = learning;
        pd.learnTarget = learning && lt == i;
        pd.repaint();
    }
    keyboard.repaint();
}

void OhRightChordsEditor::applyHints (const ohr::Suggestion* sg)
{
    for (int i = 0; i < 8; ++i)
    {
        const bool h = sg != nullptr && (i < 4 ? ((sg->typeMask >> i) & 1) : ((sg->ext >> (i - 4)) & 1));
        if (pads[(size_t) i]->hint != h) { pads[(size_t) i]->hint = h; pads[(size_t) i]->repaint(); }
    }
    // en el piano: la tecla de cada sugerencia, en la octava donde estás tocando
    keyboard.dots.clear();
    int base = 60;
    if (! chordScreen.lastNotes.empty()) base = juce::jlimit (48, 72, (chordScreen.lastNotes.front() / 12) * 12);
    auto colourOf = [] (int lv) { return lv == 0 ? Sx::lime : lv == 1 ? Sx::text : Sx::warm; };
    if (sg != nullptr)
        keyboard.dots.push_back ({ base + sg->rootPc, colourOf (sg->level) }); // la tecla del acorde elegido
    else
        for (auto& c : chordScreen.cards)
        {
            if (! c.valid) continue;
            const int note = base + c.sug.rootPc;
            bool exists = false;
            for (auto& d : keyboard.dots) if (d.first == note) exists = true;
            if (! exists) keyboard.dots.push_back ({ note, colourOf (c.sug.level) });
        }
    keyboard.repaint();
}

bool OhRightChordsEditor::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& files, bool& canMove)
{
    const auto s = d.description.toString();
    TakeChord c;
    if (s.startsWith ("chord|"))
    {
        auto parts = juce::StringArray::fromTokens (s, "|", "");
        if (parts.size() < 3) return false;
        for (auto& t : juce::StringArray::fromTokens (parts[1], ",", "")) c.notes.push_back (t.getIntValue());
        c.name = parts[2];
    }
    else if (s.startsWith ("take|"))
    {
        const int i = s.fromFirstOccurrenceOf ("|", false, false).getIntValue();
        const juce::ScopedLock sl (proc.takeLock);
        if (i < 0 || i >= (int) proc.take.size()) return false;
        c = proc.take[(size_t) i];
    }
    else return false;
    if (c.notes.empty()) return false;

    juce::MidiMessageSequence seq;
    for (int n : c.notes)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0.0);
        seq.addEvent (juce::MidiMessage::noteOff (1, n), 3839.0);
    }
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (960);
    mf.addTrack (seq);
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OhRightChords");
    dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (c.name.replace ("#", "sharp").isEmpty() ? "acorde" : c.name.replace ("#", "sharp")) + ".mid");
    f.deleteFile();
    {
        juce::FileOutputStream out (f);
        if (! out.openedOk()) return false;
        mf.writeTo (out);
    }
    files.add (f.getFullPathName());
    canMove = false;
    return true;
}

void OhRightChordsEditor::layoutPage()
{
    auto dial = [] (Dial& d, int cx, int cy, int size) { d.setBounds (cx - size / 2, cy - size / 2, size, size + 16); };
    viewBtn.setBounds (settingsBtn.getX() - 12 - viewBtn.idealWidth(), 22, viewBtn.idealWidth(), 24);
    if (page == 3)
    {
        // izquierda: tipos arriba, extensiones abajo
        for (int i = 0; i < 8; ++i)
        {
            const int col = i % 4, row = i / 4;
            pads[(size_t) i]->setBounds (40 + col * 118, 236 + row * 140, 112, 122);
        }
        dial (voicing, 572, 300, 72);
        dial (octave, 572, 430, 56);
        regDot.setBounds (520, 240, 110, 20);
        octaveKb->setBounds (636, 236, 438, 262);
        octaveKb->setKeyWidth (438.f / 7.f);
        takeStrip.setBounds (26, 548, 1048, 150);
        learnBtn.setBounds (40, 208, learnBtn.idealWidth(), 20);
    }
    else
    {
        for (int i = 0; i < 8; ++i)
        {
            const int cx = 92 + i * 122 + (i >= 4 ? 48 : 0);
            pads[(size_t) i]->setBounds (cx - 50, 314, 100, 100);
        }
        takeStrip.setBounds (26, 420, 1048, 120);
        learnBtn.setBounds (1074 - learnBtn.idealWidth(), 292, learnBtn.idealWidth(), 20);
        dial (voicing, 724, 112, 46); dial (octave, 844, 112, 46);
    }
}

void OhRightChordsEditor::showPage (int pg)
{
    page = juce::jlimit (0, 3, pg);
    if (page == 1) tabTocar.setToggleState (true, juce::dontSendNotification);
    if (page == 2) tabSinte.setToggleState (true, juce::dontSendNotification);
    for (int i = 0; i < 4; ++i) for (auto* c : pages[i]) c->setVisible (false);
    for (auto* c : pages[page]) c->setVisible (true);
    keyboard.setVisible (page != 3);
    viewBtn.setButtonText (page == 3 ? "completa" : "simple");
    layoutPage();
    content.repaint();
}

void OhRightChordsEditor::timerCallback()
{
    const int zt = proc.zoneType.load(), ze = proc.zoneExt.load();
    const int mm = proc.memMaskOut.load(), me = proc.memExtOut.load();
    const bool keyOn = proc.apvts.getRawParameterValue ("keyOn")->load() > 0.5f;
    const bool latch = proc.apvts.getRawParameterValue ("latch")->load() > 0.5f;
    for (int i = 0; i < 8; ++i)
    {
        auto& pd = *pads[(size_t) i];
        const bool held = i < 4 ? ((zt >> i) & 1) != 0 : ((ze >> (i - 4)) & 1) != 0;
        const bool lit = latch && (i < 4 ? ((mm >> i) & 1) != 0 : ((me >> (i - 4)) & 1) != 0);
        const bool dim = i < 4 && keyOn;
        if (pd.zoneHeld != held || pd.dimmed != dim || pd.lit != lit) { pd.zoneHeld = held; pd.dimmed = dim; pd.lit = lit; pd.repaint(); }
    }
    if (proc.mapVersion.load() != lastMapVersion || (learning && proc.learnTarget.load() < 0))
    {
        lastMapVersion = proc.mapVersion.load();
        if (learning)
        {
            // pasa solo al siguiente botón
            int next = -1;
            for (int i = 0; i < 8; ++i) if (pads[(size_t) i]->learnTarget) next = i + 1;
            if (next > 0 && next < 8) proc.learnTarget = next;
        }
        updateKeyNames();
    }

    const int st = (int) proc.apvts.getRawParameterValue ("style")->load();
    const bool two = st == 2 || st == 5;
    if (twoOct.getToggleState() != two) twoOct.setToggleState (two, juce::dontSendNotification);
    twoOct.setEnabled (styleRow.current == 1 || styleRow.current == 3);

    static juce::String lastName;
    const auto name = proc.apvts.state.getProperty ("presetName").toString();
    if (name != lastName) { lastName = name; presets.repaint(); presetNav.repaint(); soundSel.repaint(); }

    static uint64_t lastLo = 0, lastHi = 0;
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    if (lo != lastLo || hi != lastHi) { lastLo = lo; lastHi = hi; keyboard.repaint(); }

    chordScreen.tick();
    takeStrip.tick();
    if (page == 3 && (proc.dispRoot.load() != lastDispRoot || proc.dispMask.load() != lastDispMask || proc.dispHeld.load()))
    {
        lastDispRoot = proc.dispRoot.load(); lastDispMask = proc.dispMask.load();
        content.repaint (26, 58, 1048, 140);
    }
    if (page == 2) { synthScreen.repaint(); lfo.repaint(); }
}

void OhRightChordsEditor::buildTexture()
{
    texture = juce::Image (juce::Image::RGB, kW, kH, true);
    juce::Graphics g (texture);
    g.fillAll (Sx::bg);
    juce::Random rnd (4);
    for (int i = 0; i < kW * kH / 3; ++i)
    {
        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.025f + rnd.nextFloat() * 0.03f));
        g.fillRect (rnd.nextInt (kW), rnd.nextInt (kH), 1, 1);
    }
}

void OhRightChordsEditor::label (juce::Graphics& g, int x, int y, const juce::String& s)
{
    g.setColour (Sx::dim);
    g.setFont (monoFont (11.f));
    g.drawText (s, x, y, 400, 14, juce::Justification::centredLeft);
}

void OhRightChordsEditor::paint (juce::Graphics& g)
{
    g.fillAll (Sx::bg);
}

void OhRightChordsEditor::paintContent (juce::Graphics& g)
{
    if (! texture.isValid()) buildTexture();
    g.drawImageAt (texture, 0, 0);

    g.setColour (Sx::dim);
    g.drawRect (16, 16, 1068, 696, 1);
    g.setFont (monoFont (13.f, true));
    g.setColour (Sx::text);
    g.drawText ("ohright", 32, 24, 80, 20, juce::Justification::centredLeft);
    g.setFont (monoFont (13.f));
    g.setColour (Sx::dim);
    g.drawText ("/ chords", 96, 24, 100, 20, juce::Justification::centredLeft);

    // botones de control en el piano
    const bool zone = proc.apvts.getRawParameterValue ("zone")->load() > 0.5f;
    if (zone && page != 3)
    {
        int lo = 127, hi = 0;
        for (auto& m : proc.noteMap) if (m.load() >= 36) { lo = juce::jmin (lo, m.load()); hi = juce::jmax (hi, m.load()); }
        if (lo <= hi)
        {
            const float kw = (float) keyboard.getWidth() / 36.f;
            auto xOf = [&] (int n) { int w = 0; for (int k = 36; k < n; ++k) if (! juce::MidiMessage::isMidiNoteBlack (k)) ++w; return (float) keyboard.getX() + kw * (float) w; };
            const float x0 = xOf (lo), x1 = xOf (hi + 1);
            g.setColour (Sx::lime);
            g.fillRect (x0, (float) keyboard.getY() - 8.f, x1 - x0, 1.4f);
            label (g, (int) x1 + 8, keyboard.getY() - 15, "teclas de los botones");
        }
    }

    if (page == 3)
    {
        // pantalla: el acorde que suena
        g.setColour (Sx::line);
        g.drawRect (26, 58, 1048, 140, 1);
        const int root = proc.dispRoot.load();
        if (root >= 0)
        {
            const auto sfx = juce::String (ohr::chordSuffix (proc.dispMask.load()));
            g.setColour (proc.dispHeld.load() ? Sx::lime : Sx::lime.withAlpha (0.45f));
            g.setFont (tallFont (110.f));
            g.drawText (juce::String (ohr::noteName (root)) + sfx, 44, 66, 640, 124, juce::Justification::centredLeft);
            juce::String ns;
            const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
            for (int n = 0; n < 128; ++n)
                if (n < 64 ? ((lo >> n) & 1ull) : ((hi >> (n - 64)) & 1ull)) ns << ohr::noteName (n) << juce::String (n / 12 - 2) << "  ";
            g.setFont (monoFont (14.f));
            g.setColour (Sx::text);
            g.drawText (ns, 700, 120, 360, 24, juce::Justification::centredRight);
        }
        else
        {
            g.setColour (Sx::dim);
            g.setFont (monoFont (15.f));
            g.drawText (U ("mantené un tipo con la izquierda y tocá una tecla con la derecha"), 44, 66, 1000, 124, juce::Justification::centredLeft);
        }
        label (g, 40, 512, U ("tipos arriba, extensiones abajo (se suman)"));
        label (g, 636, 512, U ("la tecla elige la fundamental; voicing elige la inversi\xc3\xb3n"));
    }
    if (page == 0)
    {
        label (g, 32, 296, "tipo  (mantener apretado)");
        label (g, 92 + 4 * 122 + 48 - 50, 296, U ("extensi\xc3\xb3n  (mantener, se suman)"));
        g.setColour (Sx::dim);
        g.drawVerticalLine (92 + 3 * 122 + 85, 304.f, 404.f);
    }
    else if (page == 1)
    {
        label (g, 360, 60, "estilo");
        label (g, 360, 122, "ritmo");
        g.setColour (Sx::line);
        g.drawRect (354, 140, 300, 122, 1);
        g.setColour (Sx::dim);
        for (int i = 0; i < 6; ++i) g.drawVerticalLine (362 + i * 48, 168.f, 214.f);
        label (g, 700, 60, "acorde");
        label (g, 700, 280, "botones");
        label (g, 26, 340, "fx");
        label (g, 470, 340, "bajo");
    }
    else if (page == 2)
    {
        label (g, 790, 230, "lfo");
        label (g, 26, 334, "osc 1");
        label (g, 26, 404, "osc 2");
        label (g, 26, 504, U ("car\xc3\xa1" "cter"));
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
    const float sc = (float) getWidth() / (float) kW;
    content.setBounds (0, 0, kW, kH);
    content.setTransform (juce::AffineTransform::scale (sc));
    proc.apvts.state.setProperty ("uiW", getWidth(), nullptr);
}

void OhRightChordsEditor::layoutContent()
{
    auto dial = [] (Dial& d, int cx, int cy, int size) { d.setBounds (cx - size / 2, cy - size / 2, size, size + 16); };

    // cabecera
    presetNav.setBounds (210, 22, 300, 24);
    soundSel.setBounds (530, 23, soundSel.idealWidth() + 40, 22);
    soundDot.setBounds (730, 24, 80, 20);
    midiDot.setBounds (810, 24, 90, 20);
    settingsBtn.setBounds (1074 - settingsBtn.idealWidth(), 22, settingsBtn.idealWidth(), 24);
    tabTocar.setBounds (210, 22, tabTocar.idealWidth(), 24);
    tabSinte.setBounds (210 + tabTocar.idealWidth() + 6, 22, tabSinte.idealWidth(), 24);
    backBtn.setBounds (1074 - backBtn.idealWidth(), 22, backBtn.idealWidth(), 24);

    // ---- principal
    chordScreen.setBounds (26, 58, 1048, 228);
    for (int i = 0; i < 8; ++i)
    {
        const int cx = 92 + i * 122 + (i >= 4 ? 48 : 0);
        pads[(size_t) i]->setBounds (cx - 50, 314, 100, 100);
    }
    learnBtn.setBounds (1074 - learnBtn.idealWidth(), 292, learnBtn.idealWidth(), 20);
    takeStrip.setBounds (26, 420, 1048, 120);

    // ---- ajustes de toque
    presets.setBounds (26, 76, 300, 250);
    styleRow.setBounds (360, 78, styleRow.idealWidth(), 22);
    twoOct.setBounds (styleRow.getRight() + 10, 78, twoOct.idealWidth(), 22);
    rateRow.gap = 4;
    rateRow.setBounds (364, 154, rateRow.idealWidth(), 62);
    patternRow.setBounds (364, 232, patternRow.idealWidth(), 20);
    dial (speed, 676, 196, 38);
    dial (voicing, 724, 112, 46); dial (transpose, 784, 112, 46); dial (octave, 844, 112, 46); dial (volume, 904, 112, 46);
    keyOnBtn.setBounds (960, 82, keyOnBtn.idealWidth(), 22);
    keyRoot.setBounds (960, 108, keyRoot.idealWidth(), 22);
    scale.setBounds (keyRoot.getRight() + 4, 108, scale.idealWidth(), 22);
    playRow.setBounds (700, 300, playRow.idealWidth(), 22);
    zoneBtn.setBounds (700, 334, zoneBtn.idealWidth(), 20);
    secretBtn.setBounds (zoneBtn.getRight() + 8, 334, secretBtn.idealWidth(), 20);
    latchBtn.setBounds (secretBtn.getRight() + 8, 334, latchBtn.idealWidth(), 20);
    Dial* fx[7] = { &chorus, &delay, &repeat, &reverb, &tone, &attack, &release };
    for (int i = 0; i < 7; ++i) dial (*fx[i], 50 + i * 54, 400, 42);
    delayTime.setBounds (26, 448, delayTime.idealWidth(), 18);
    bassRow.setBounds (470, 360, bassRow.idealWidth(), 22);
    dial (bassOct, 500, 420, 38); dial (bassVol, 556, 420, 38);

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
    monoBtn.setBounds (26, 470, monoBtn.idealWidth(), 22);
    Dial* ch[5] = { &wowD, &crushD, &penvD, &pdecD, &kdecD };
    for (int i = 0; i < 5; ++i) dial (*ch[i], 330 + i * 60, 512, 38);
    ftype.setBounds (700, 350, ftype.idealWidth(), 22);
    Dial* fl[4] = { &cut, &res, &drive, &fenv };
    for (int i = 0; i < 4; ++i) dial (*fl[i], 726 + i * 64, 412, 48);
    for (int i = 0; i < 4; ++i)
    {
        envSliders[(size_t) i]->setBounds (700 + i * 24, 486, 14, 46);
        envSliders[(size_t) i + 4]->setBounds (880 + i * 24, 486, 14, 46);
    }

    keyboard.setBounds (26, 560, 1048, 140);
    keyboard.setKeyWidth (1048.f / 36.f);
    texture = {};
}
