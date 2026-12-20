#include "PluginEditor.h"

using namespace ohr;

juce::Font sansFont (float h, bool bold, float kern)
{
    return juce::Font (juce::FontOptions().withHeight (h).withStyle (bold ? "Bold" : "Regular").withKerningFactor (kern));
}

juce::Font monoFont (float h, bool bold)
{
    return juce::Font (juce::FontOptions().withName (juce::Font::getDefaultMonospacedFontName())
                                          .withHeight (h).withStyle (bold ? "Bold" : "Regular"));
}

static float textWidth (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }

//==============================================================================
OhLookAndFeel::OhLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, Col::ink);
    setColour (juce::PopupMenu::backgroundColourId, Col::panel);
    setColour (juce::PopupMenu::textColourId, Col::ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Col::ink);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextEditor::textColourId, Col::ink);
    setColour (juce::TextEditor::highlightColourId, Col::gold.withAlpha (0.3f));
    setColour (juce::CaretComponent::caretColourId, Col::ink);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xFFD5D5DA));
    setColour (juce::AlertWindow::backgroundColourId, Col::panel);
    setColour (juce::AlertWindow::textColourId, Col::ink);
    setColour (juce::TextButton::buttonColourId, Col::panel);
    setColour (juce::TextButton::textColourOffId, Col::ink);
}

void OhLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float start, float end, juce::Slider& s)
{
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float R = (float) juce::jmin (w, h) * 0.27f;
    const float angle = start + pos * (end - start);

    // marcas
    g.setColour (Col::grey.withAlpha (0.55f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.f;
        const float len = (i % 5 == 0) ? 7.f : 4.f;
        g.drawLine ({ c.getPointOnCircumference (R + 11.f, a), c.getPointOnCircumference (R + 11.f + len, a) }, 1.2f);
    }

    // escala
    g.setFont (monoFont (10.f));
    g.setColour (Col::grey.darker (0.3f));
    auto lbl = [&] (double v, float a)
    {
        auto p = c.getPointOnCircumference (R + 30.f, a);
        g.drawText (s.getTextFromValue (v), juce::Rectangle<float> (p.x - 22.f, p.y - 7.f, 44.f, 14.f), juce::Justification::centred);
    };
    if (w >= 110)
    {
        lbl (s.getMinimum(), start);
        lbl (s.getMaximum(), end);
        lbl (s.getMinimum() + (s.getMaximum() - s.getMinimum()) * 0.5, 0.f + juce::MathConstants<float>::twoPi);
    }

    // arco dorado
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (start + end) * 0.5f : start;
    if (std::abs (angle - from) > 0.001f)
    {
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, R + 5.f, R + 5.f, 0.f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (Col::gold);
        g.strokePath (arc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // perilla
    juce::Path body; body.addEllipse (c.x - R, c.y - R, R * 2.f, R * 2.f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.22f), 16, { 0, 7 }).drawForPath (g, body);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x, c.y - R, juce::Colour (0xFFF0F0F2), c.x, c.y + R, false));
    g.fillPath (body);
    g.setColour (juce::Colour (0xFFE4E4E8));
    g.strokePath (body, juce::PathStrokeType (1.f));

    g.setColour (Col::ink);
    g.drawLine ({ c.getPointOnCircumference (R * 0.08f, angle), c.getPointOnCircumference (R * 0.72f, angle) }, 2.6f);
}

void OhLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (Col::panel);
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (box.isMouseOver (true) ? Col::grey : Col::border);
    g.drawRoundedRectangle (r, 10.f, 1.f);
    juce::Path arrow;
    const float ax = (float) w - 18.f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 4.f, ay - 2.f); arrow.lineTo (ax, ay + 2.f); arrow.lineTo (ax + 4.f, ay - 2.f);
    g.setColour (Col::grey);
    g.strokePath (arrow, juce::PathStrokeType (1.5f));
}

juce::Font OhLookAndFeel::getComboBoxFont (juce::ComboBox&) { return sansFont (13.5f, true); }

void OhLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (10, 1, box.getWidth() - 32, box.getHeight() - 2);
    l.setFont (getComboBoxFont (box));
}

void OhLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (Col::panel);
    g.setColour (Col::border);
    g.drawRect (0, 0, w, h);
}

juce::Font OhLookAndFeel::getPopupMenuFont() { return sansFont (14.f); }

void OhLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (Col::panel);
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 8.f);
}

void OhLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t)
{
    g.setColour (t.hasKeyboardFocus (true) ? Col::grey : Col::border);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.f, (float) h - 1.f, 8.f, 1.f);
}

void OhLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (over ? Col::light : Col::panel);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (Col::border);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
}

void OhLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (Col::ink);
    g.setFont (sansFont (12.f, true, 0.06f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

//==============================================================================
void Pill::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const float rad = r.getHeight() * 0.5f;
    const bool on = solid || getToggleState();

    juce::Colour fill = Col::panel, text = Col::ink;
    if (on && style == Black) { fill = Col::ink; text = juce::Colours::white; }
    if (on && style == Gold)  { fill = Col::gold; text = Col::ink; }
    if (over && ! on) fill = Col::light;
    if (down) fill = fill.darker (0.06f);

    if (on && style != Plain)
    {
        juce::Path p; p.addRoundedRectangle (r, rad);
        juce::DropShadow (juce::Colours::black.withAlpha (0.15f), 10, { 0, 3 }).drawForPath (g, p);
    }
    g.setColour (fill);
    g.fillRoundedRectangle (r, rad);
    if (! on || style == Plain)
    {
        g.setColour (Col::border.darker (0.05f));
        g.drawRoundedRectangle (r, rad, 1.f);
    }

    auto tr = r.reduced (rad * 0.8f, 0);
    if (style == Gold)
    {
        const float d = 6.f;
        g.setColour (on ? Col::ink : juce::Colour (0xFFCFCFD3));
        g.fillEllipse (tr.getRight() - d, r.getCentreY() - d * 0.5f, d, d);
        tr.removeFromRight (d + 4.f);
    }

    g.setColour (text);
    if (sub.isNotEmpty())
    {
        auto top = tr.withTrimmedBottom (r.getHeight() * 0.42f);
        g.setFont (sansFont (13.5f, true, 0.08f));
        g.drawText (getButtonText(), top.withTrimmedTop (r.getHeight() * 0.12f), juce::Justification::centredLeft);
        g.setFont (sansFont (10.f));
        g.setColour (text.withAlpha (0.75f));
        g.drawText (sub, tr.withTrimmedTop (r.getHeight() * 0.52f).withTrimmedBottom (r.getHeight() * 0.1f), juce::Justification::centredLeft);
    }
    else
    {
        g.setFont (sansFont (12.f, true, 0.06f));
        g.drawText (getButtonText(), tr, juce::Justification::centred);
    }
}

//==============================================================================
void Tile::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const bool on = getToggleState();
    const float alpha = (dimmed && ! zoneHeld) ? 0.4f : 1.f;

    juce::Colour fill = zoneHeld ? Col::ink : (over ? Col::light.brighter (0.4f) : Col::panel);
    if (down) fill = fill.darker (0.05f);
    g.setColour (fill.withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (r, 12.f);
    if (! zoneHeld)
    {
        g.setColour ((on ? Col::border.darker (0.15f) : Col::border).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (r, 12.f, 1.f);
    }

    auto in = r.reduced (12.f, 10.f);
    g.setFont (monoFont (10.f));
    g.setColour ((zoneHeld ? juce::Colours::white.withAlpha (0.6f) : Col::grey).withMultipliedAlpha (alpha));
    g.drawText (juce::String (num).paddedLeft ('0', 2), in.removeFromTop (12.f), juce::Justification::centredLeft);

    const float d = 7.f;
    g.setColour (((on || zoneHeld) ? Col::gold : juce::Colour (0xFFD2D2D6)).withMultipliedAlpha (alpha));
    g.fillEllipse (r.getRight() - 12.f - d, r.getY() + 11.f, d, d);

    g.setFont (sansFont (15.f, true, 0.02f));
    g.setColour ((zoneHeld ? juce::Colours::white : on ? Col::ink : juce::Colour (0xFFA9A9AE)).withMultipliedAlpha (alpha));
    g.drawText (getButtonText(), in.removeFromBottom (20.f), juce::Justification::centredLeft);
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& a, const juce::String& id, const juce::String& l) : label (l)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (a, id, slider);

    auto* param = a.getParameter (id);
    if (dynamic_cast<juce::AudioParameterInt*> (param) != nullptr)
        slider.textFromValueFunction = [] (double v) { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i); };
    else if (id == "volume")
        slider.textFromValueFunction = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; };
    else
        slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
    if (id == "bassOct")
        slider.textFromValueFunction = [] (double v) { return "-" + juce::String (juce::roundToInt (v)); };
    if (id == "chCh" || id == "chBass")
        slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)); };
    if (id == "s_cut")
        slider.textFromValueFunction = [] (double v) { return v >= 1000.0 ? juce::String (v / 1000.0, 1) + "k" : juce::String (juce::roundToInt (v)); };
    if (id == "s_aa" || id == "s_ad" || id == "s_ar" || id == "s_fa" || id == "s_fd" || id == "s_fr")
        slider.textFromValueFunction = [] (double v) { return v < 1.0 ? juce::String (juce::roundToInt (v * 1000.0)) + "ms" : juce::String (v, 2) + "s"; };
    if (id == "s_lrate")
        slider.textFromValueFunction = [] (double v) { return juce::String (v, v < 1.0 ? 2 : 1) + "Hz"; };
    if (id == "s_fine")
        slider.textFromValueFunction = [] (double v) { const int i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i) + "ct"; };
    if (id == "s_fenv")
        slider.textFromValueFunction = [] (double v) { const int i = juce::roundToInt (v * 100.0); return (i > 0 ? "+" : "") + juce::String (i) + "%"; };
    if (id == "s_level")
        slider.textFromValueFunction = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + "dB"; };
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.onValueChange = [this] { repaint(); };
}

void Knob::resized()
{
    auto r = getLocalBounds();
    slider.setBounds (r.removeFromTop (r.getWidth()));
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    r.removeFromTop (getWidth());
    g.setColour (Col::ink);
    g.setFont (sansFont (11.f, true, 0.12f));
    g.drawText (label, r.removeFromTop (18), juce::Justification::centred);
    g.setColour (Col::grey.darker (0.2f));
    g.setFont (monoFont (11.5f));
    g.drawText (slider.getTextFromValue (slider.getValue()), r.removeFromTop (16), juce::Justification::centred);
}

//==============================================================================
LabeledCombo::LabeledCombo (juce::AudioProcessorValueTreeState& a, const juce::String& id, const juce::String& l) : label (l)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
        box.addItemList (p->choices, 1);
    addAndMakeVisible (box);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (a, id, box);
}

void LabeledCombo::resized() { box.setBounds (getLocalBounds().withTrimmedTop (20)); }

void LabeledCombo::paint (juce::Graphics& g)
{
    g.setColour (Col::grey);
    g.setFont (sansFont (10.5f, true, 0.14f));
    g.drawText (label, getLocalBounds().removeFromTop (16), juce::Justification::centredLeft);
}

//==============================================================================
ChordCircle::ChordCircle (OhRightChordsProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }

void ChordCircle::tick()
{
    const int root = proc.dispRoot.load();
    const uint32_t mask = proc.dispMask.load();
    const bool held = proc.dispHeld.load();
    if (held && (root != lastRoot || mask != lastMask)) pulse = 1.f;
    if (! held) lastRoot = -2; else { lastRoot = root; lastMask = mask; }
    pulse *= 0.86f;
    repaint();
}

void ChordCircle::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.29f;

    if (! halo.isValid() || halo.getWidth() != getWidth() * 2)
    {
        halo = juce::Image (juce::Image::ARGB, getWidth() * 2, getHeight() * 2, true);
        juce::Graphics hg (halo);
        juce::Random rnd (7);
        const float hc_x = (float) getWidth(), hc_y = (float) getHeight();
        for (int i = 0; i < 5200; ++i)
        {
            const float a = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
            const float u = rnd.nextFloat();
            const float spread = R * 0.85f;
            const float d = (R + 1.5f + spread * std::pow (u, 2.2f)) * 2.f;
            const float fade = std::pow (1.f - u, 1.3f);
            const float sz = 1.1f + rnd.nextFloat() * 1.6f;
            hg.setColour (Col::ink.withAlpha (juce::jlimit (0.f, 1.f, fade * (0.25f + 0.65f * rnd.nextFloat()))));
            hg.fillEllipse (hc_x + std::cos (a) * d, hc_y + std::sin (a) * d, sz, sz);
        }
    }

    const bool held = proc.dispHeld.load();
    const float scale = 0.5f * (1.f + 0.07f * pulse + (held ? 0.02f : 0.f));
    g.setOpacity (held ? 1.f : 0.75f);
    g.drawImageTransformed (halo, juce::AffineTransform::translation (-getWidth() * 1.f, -getHeight() * 1.f)
                                      .scaled (scale).translated (c.x, c.y));
    g.setOpacity (1.f);

    // círculo
    juce::Path circ; circ.addEllipse (c.x - R, c.y - R, R * 2.f, R * 2.f);
    juce::DropShadow (Col::ink.withAlpha (0.55f), 6, {}).drawForPath (g, circ);
    g.setColour (Col::panel);
    g.fillPath (circ);
    g.setColour (Col::ink.withAlpha (0.9f));
    g.strokePath (circ, juce::PathStrokeType (1.6f));

    auto& a = proc.apvts;
    auto val = [&a] (const char* id) { return a.getRawParameterValue (id)->load(); };
    const bool keyOn = val ("keyOn") > 0.5f;
    const int keyRoot = (int) val ("keyRoot"), sc = (int) val ("scale");
    const int spelling = keyOn ? (keyPrefersFlats (keyRoot, sc) ? 2 : 1) : 0;

    juce::String top = keyOn ? juce::String (noteName (keyRoot, spelling)) + " " + U (scales()[(size_t) sc].name).toUpperCase()
                             : U ("CROM\xc3\x81TICO");
    if (auto* st = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter ("style")))
        if (st->getIndex() > 0) top << U (" \xc2\xb7 ") << st->getCurrentChoiceName().toUpperCase();

    g.setColour (Col::grey);
    g.setFont (sansFont (9.f, true, 0.14f));
    g.drawText (top, juce::Rectangle<float> (c.x - R, c.y - R * 0.52f, R * 2.f, 12.f), juce::Justification::centred);

    const int root = proc.dispRoot.load();
    const uint32_t mask = proc.dispMask.load();
    if (root < 0)
    {
        g.setColour (Col::ink);
        g.setFont (monoFont (34.f));
        g.drawText (juce::String::fromUTF8 ("\xe2\x80\x94"), juce::Rectangle<float> (c.x - R, c.y - 22.f, R * 2.f, 40.f), juce::Justification::centred);
        g.setColour (Col::grey);
        g.setFont (monoFont (10.f));
        g.drawText (U ("toc\xc3\xa1 una nota"), juce::Rectangle<float> (c.x - R, c.y + 22.f, R * 2.f, 14.f), juce::Justification::centred);
        return;
    }

    const juce::String name = juce::String (noteName (root, spelling)) + juce::String (chordSuffix (mask));
    float fs = 38.f;
    while (fs > 16.f && textWidth (monoFont (fs), name) > R * 1.7f) fs -= 1.f;
    g.setColour (held ? Col::ink : Col::grey);
    g.setFont (monoFont (fs));
    g.drawText (name, juce::Rectangle<float> (c.x - R, c.y - 24.f, R * 2.f, 44.f), juce::Justification::centred);

    juce::StringArray names;
    for (int i = 0; i < 24; ++i)
        if ((mask >> i) & 1u) names.addIfNotAlreadyThere (noteName (root + i, spelling));
    g.setColour (Col::grey);
    g.setFont (monoFont (10.f));
    g.drawText (names.joinIntoString (U (" \xc2\xb7 ")), juce::Rectangle<float> (c.x - R, c.y + 22.f, R * 2.f, 14.f), juce::Justification::centred);
}

//==============================================================================
bool OhKeyboard::sounding (int n) const
{
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    return n < 64 ? ((lo >> n) & 1ull) != 0 : ((hi >> (n - 64)) & 1ull) != 0;
}

static int zoneLabelIndex (int note)
{
    switch (note)
    {
        case 36: return 0; case 38: return 1; case 40: return 2; case 41: return 3;
        case 43: return 4; case 45: return 5; case 47: return 6; case 48: return 7;
        default: return -1;
    }
}

void OhKeyboard::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool over, juce::Colour, juce::Colour)
{
    const bool zone = proc.apvts.getRawParameterValue ("zone")->load() > 0.5f
                      && note >= OhRightChordsProcessor::kZoneLow && note <= OhRightChordsProcessor::kZoneHigh;
    juce::Colour fill = zone ? Col::light : Col::panel;
    if (over) fill = fill.interpolatedWith (Col::gold, 0.12f);
    if (sounding (note) && ! zone) fill = Col::gold.withAlpha (0.85f);
    if (down) fill = zone ? Col::ink : Col::gold;
    g.setColour (fill);
    g.fillRect (area.reduced (0.5f, 0));
    g.setColour (Col::border);
    g.drawLine (area.getRight(), area.getY(), area.getRight(), area.getBottom(), 1.f);

    static const char* labels[8] = { "DIM", "MIN", "MAJ", "SUS", "6", "m7", "M7", "9" };
    const int zi = zoneLabelIndex (note);
    if (zone && zi >= 0)
    {
        g.setFont (sansFont (9.f, true));
        g.setColour (down ? juce::Colours::white : Col::ink);
        g.drawText (labels[zi], area.removeFromBottom (18.f), juce::Justification::centred);
    }
    else if (note % 12 == 0)
    {
        g.setFont (monoFont (9.f));
        g.setColour (Col::grey);
        g.drawText ("C" + juce::String (note / 12 - 2), area.removeFromBottom (18.f), juce::Justification::centred);
    }
}

void OhKeyboard::drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool over, juce::Colour)
{
    const bool zone = proc.apvts.getRawParameterValue ("zone")->load() > 0.5f
                      && note >= OhRightChordsProcessor::kZoneLow && note <= OhRightChordsProcessor::kZoneHigh;
    juce::Colour fill = zone ? juce::Colour (0xFFC4C4C8) : Col::ink;
    if (over) fill = fill.interpolatedWith (Col::gold, 0.3f);
    if ((sounding (note) && ! zone) || down) fill = Col::gold;
    g.setColour (fill);
    g.fillRoundedRectangle (area.withTrimmedTop (-4.f), 3.f);
}

//==============================================================================
juce::File PresetBrowser::userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("OhRight").getChildFile ("OhRightChords").getChildFile ("Presets");
}

PresetBrowser::PresetBrowser (OhRightChordsProcessor& p) : proc (p)
{
    search.setTextToShowWhenEmpty ("Buscar...", Col::grey);
    search.setFont (sansFont (13.f));
    search.setIndents (10, 7);
    search.onTextChange = [this] { refresh(); };
    addAndMakeVisible (search);

    list.setRowHeight (32);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    saveBtn.solid = true;
    saveBtn.onClick = [this] { save(); };
    deleteBtn.onClick = [this] { remove(); };
    addAndMakeVisible (saveBtn);
    addAndMakeVisible (deleteBtn);
    refresh();
}

void PresetBrowser::refresh()
{
    rows.clear();
    const auto q = search.getText().trim().toLowerCase();
    auto match = [&q] (const juce::String& s) { return q.isEmpty() || s.toLowerCase().contains (q); };

    const auto& pt = patches();
    total = (int) pt.size();
    juce::String lastGroup;
    for (int i = 0; i < (int) pt.size(); ++i)
        if (match (U (pt[(size_t) i].name)))
        {
            const auto grp = U (pt[(size_t) i].group);
            if (grp != lastGroup) { rows.push_back ({ true, grp, -1, {} }); lastGroup = grp; }
            rows.push_back ({ false, U (pt[(size_t) i].name), i, {} });
        }
    bool header = false;

    auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.xml");
    files.sort();
    total += files.size();
    header = false;
    for (auto& f : files)
        if (match (f.getFileNameWithoutExtension()))
        {
            if (! header) { rows.push_back ({ true, U ("M\xc3\x8dOS"), -1, {} }); header = true; }
            rows.push_back ({ false, f.getFileNameWithoutExtension(), -1, f });
        }

    list.updateContent();
    list.repaint();
    repaint();
}

void PresetBrowser::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().reduced (18, 0);
    r.removeFromTop (22);
    auto title = r.removeFromTop (16);
    g.setColour (Col::ink.withAlpha (0.8f));
    g.setFont (sansFont (11.f, true, 0.18f));
    g.drawText ("PRESETS", title, juce::Justification::centredLeft);
    g.setColour (Col::grey);
    g.setFont (monoFont (10.5f));
    g.drawText (juce::String (total), title, juce::Justification::centredRight);
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced (18, 0);
    r.removeFromTop (46);
    search.setBounds (r.removeFromTop (34));
    r.removeFromTop (10);
    auto bottom = r.removeFromBottom (60);
    list.setBounds (r);
    bottom.removeFromTop (14);
    bottom = bottom.removeFromTop (34);
    saveBtn.setBounds (bottom.removeFromLeft (bottom.getWidth() / 2 - 4));
    bottom.removeFromLeft (8);
    deleteBtn.setBounds (bottom);
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (row < 0 || row >= (int) rows.size()) return;
    const auto& rw = rows[(size_t) row];
    if (rw.header)
    {
        g.setColour (Col::grey);
        g.setFont (sansFont (10.f, true, 0.16f));
        g.drawText (rw.text, 6, 0, w - 6, h - 4, juce::Justification::bottomLeft);
        return;
    }
    const bool cur = proc.apvts.state.getProperty ("presetName").toString() == rw.text;
    if (cur)
    {
        g.setColour (Col::ink);
        g.fillRoundedRectangle (0.f, 2.f, (float) w, (float) h - 4.f, 7.f);
    }
    g.setColour (cur ? juce::Colours::white : Col::ink);
    g.setFont (sansFont (13.f, false, 0.02f));
    g.drawText (rw.text.toUpperCase(), 12, 0, w - 16, h, juce::Justification::centredLeft);
}

void PresetBrowser::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row < 0 || row >= (int) rows.size() || rows[(size_t) row].header) return;
    const auto& rw = rows[(size_t) row];
    if (rw.factory >= 0)
        proc.setCurrentProgram (rw.factory);
    else if (auto xml = juce::XmlDocument::parse (rw.file))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (proc.apvts.state.getType()))
        {
            proc.apvts.replaceState (tree);
            proc.apvts.state.setProperty ("presetName", rw.text, nullptr);
        }
    }
    list.repaint();
    if (onPresetLoaded) onPresetLoaded();
}

void PresetBrowser::save()
{
    dialog = std::make_unique<juce::AlertWindow> ("GUARDAR PRESET", "Nombre del preset", juce::MessageBoxIconType::NoIcon, this);
    dialog->setLookAndFeel (&getLookAndFeel());
    dialog->addTextEditor ("name", "", "");
    dialog->addButton ("GUARDAR", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int result)
    {
        const auto name = juce::File::createLegalFileName (dialog->getTextEditorContents ("name").trim());
        dialog.reset();
        if (result != 1 || name.isEmpty()) return;
        userFolder().createDirectory();
        proc.apvts.state.setProperty ("presetName", name, nullptr);
        if (auto xml = proc.apvts.copyState().createXml())
            xml->writeTo (userFolder().getChildFile (name + ".xml"));
        refresh();
        if (onPresetLoaded) onPresetLoaded();
    }), false);
}

void PresetBrowser::remove()
{
    const auto cur = proc.apvts.state.getProperty ("presetName").toString();
    auto f = userFolder().getChildFile (juce::File::createLegalFileName (cur) + ".xml");
    if (cur.isNotEmpty() && f.existsAsFile())
    {
        f.moveToTrash();
        refresh();
    }
}

//==============================================================================
OhRightChordsEditor::OhRightChordsEditor (OhRightChordsProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyRoot (p.apvts, "keyRoot", "TONO"), scale (p.apvts, "scale", "ESCALA"), sound (p.apvts, "preset", "SONIDO"),
      style (p.apvts, "style", "ESTILO"), rate (p.apvts, "rate", "RITMO"), pattern (p.apvts, "pattern", U ("PATR\xc3\x93N")),
      bassMode (p.apvts, "bassMode", "BAJO"), playStyle (p.apvts, "playStyle", "BOTONES (COMO EL ORCHID)"),
      voicing (p.apvts, "voicing", "VOICING"), transpose (p.apvts, "transpose", "TRANSPONER"), octave (p.apvts, "octave", "OCTAVA"),
      speed (p.apvts, "speed", "VELOCIDAD"), bassOct (p.apvts, "bassOct", "OCTAVA"), bassVol (p.apvts, "bassVol", "VOLUMEN"),
      chCh (p.apvts, "chCh", "CANAL ACORDES"), chBass (p.apvts, "chBass", "CANAL BAJO"),
      tone (p.apvts, "tone", "TONO"), attack (p.apvts, "attack", "ATAQUE"), release (p.apvts, "release", "SOLTAR"),
      chorus (p.apvts, "chorus", "CHORUS"), reverb (p.apvts, "reverb", "REVERB"), volume (p.apvts, "volume", "VOLUMEN"),
      w1 (p.apvts, "s_w1", "ONDA 1"), w2 (p.apvts, "s_w2", "ONDA 2"), ftype (p.apvts, "s_ftype", "FILTRO"),
      ltgt (p.apvts, "s_ltgt", "LFO MUEVE"), dlyTime (p.apvts, "dly_time", "TIEMPO"),
      o1 (p.apvts, "s_o1", "OCT 1"), o2 (p.apvts, "s_o2", "OCT 2"), semi (p.apvts, "s_semi", "SEMI 2"), fine (p.apvts, "s_fine", "FINO 2"),
      mix (p.apvts, "s_mix", "MEZCLA"), sub (p.apvts, "s_sub", "SUB"), noise (p.apvts, "s_noise", "RUIDO"),
      uni (p.apvts, "s_uni", "UNISON"), det (p.apvts, "s_det", "DETUNE"), fm (p.apvts, "s_fm", "FM"), level (p.apvts, "s_level", "NIVEL"),
      cut (p.apvts, "s_cut", "CORTE"), res (p.apvts, "s_res", "RESO"), drive (p.apvts, "s_drive", "DRIVE"), fenv (p.apvts, "s_fenv", "ENV"),
      aa (p.apvts, "s_aa", "ATAQUE"), ad (p.apvts, "s_ad", "DECAY"), as (p.apvts, "s_as", "SUSTAIN"), ar (p.apvts, "s_ar", "SOLTAR"),
      fa (p.apvts, "s_fa", "ATAQUE"), fd (p.apvts, "s_fd", "DECAY"), fs (p.apvts, "s_fs", "SUSTAIN"), fr (p.apvts, "s_fr", "SOLTAR"),
      lrate (p.apvts, "s_lrate", "VELOCIDAD"), ldepth (p.apvts, "s_ldepth", "CANTIDAD"), glide (p.apvts, "s_glide", "GLIDE"),
      dlyMix (p.apvts, "dly_mix", "DELAY"), dlyFb (p.apvts, "dly_fb", "REPETIC."),
      circle (p), browser (p), keyboard (p)
{
    setLookAndFeel (&lnf);

    const char* tabNames[kTabs] = { "INICIO", "ESTILO", "BAJO", "SONIDO", "SINTE", "MOVIMIENTO", "TONALIDAD" };
    for (int i = 0; i < kTabs; ++i)
    {
        tabs[(size_t) i] = std::make_unique<Pill> (tabNames[i], Pill::Black);
        tabs[(size_t) i]->setRadioGroupId (4242);
        tabs[(size_t) i]->onClick = [this, i] { showTab (i); };
        addAndMakeVisible (*tabs[(size_t) i]);
    }

    const char* tileNames[8] = { "DIM", "MIN", "MAJ", "SUS", "6", "m7", "M7", "9" };
    for (int i = 0; i < 8; ++i)
    {
        tiles[(size_t) i] = std::make_unique<Tile> (i + 1, tileNames[i]);
        btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            p.apvts, i < 4 ? ID::types[i] : ID::exts[i - 4], *tiles[(size_t) i]));
        addAndMakeVisible (*tiles[(size_t) i]);
        pages[0].push_back (tiles[(size_t) i].get());
    }

    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "keyOn", keyOnBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "zone", zoneBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "sound", soundBtn));
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "midiOut", midiBtn));
    keyOnBtn.onClick = [this] { repaint(); };
    zoneBtn.onClick = [this] { keyboard.repaint(); };
    presetPill.setInterceptsMouseClicks (false, false);

    for (juce::Component* c : { (juce::Component*) &presetPill, (juce::Component*) &soundBtn, (juce::Component*) &midiBtn,
                                (juce::Component*) &browser, (juce::Component*) &keyboard })
        addAndMakeVisible (c);

    pages[0].insert (pages[0].end(), { &circle, &voicing, &transpose, &keyOnBtn, &zoneBtn });
    pages[1] = { &style, &rate, &pattern, &speed, &octave, &playStyle, &secretBtn };
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "secret", secretBtn));
    pages[2] = { &bassMode, &bassOct, &bassVol };
    pages[3] = { &sound, &tone, &attack, &release, &chorus, &reverb, &volume };
    pages[4] = { &w1, &w2, &o1, &o2, &semi, &fine, &mix, &sub, &noise, &uni, &det, &fm, &level, &ftype, &cut, &res, &drive, &fenv, &useSynthBtn };
    pages[5] = { &aa, &ad, &as, &ar, &fa, &fd, &fs, &fr, &ltgt, &lrate, &ldepth, &monoBtn, &glide, &dlyTime, &dlyMix, &dlyFb };
    pages[6] = { &keyRoot, &scale, &chCh, &chBass };
    btnAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "s_mono", monoBtn));
    useSynthBtn.onClick = [this]
    {
        auto* prm = proc.apvts.getParameter ("preset");
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) kCustomSound));
    };
    for (Knob* k : { &o1, &o2, &semi, &fine, &mix, &sub, &noise, &uni, &det, &fm, &level, &cut, &res, &drive, &fenv,
                     &aa, &ad, &as, &ar, &fa, &fd, &fs, &fr, &lrate, &ldepth, &glide })
        k->slider.addMouseListener (&switcher, false);
    for (LabeledCombo* c : { &w1, &w2, &ftype, &ltgt })
        c->box.addMouseListener (&switcher, true);
    monoBtn.addMouseListener (&switcher, false);
    for (auto& pg : pages)
        for (auto* c : pg) addChildComponent (c);

    browser.onPresetLoaded = [this] { repaint(); };

    keyboard.setAvailableRange (36, 96);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (3);
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, Col::border);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, Col::panel);
    keyboard.setWantsKeyboardFocus (false);

    presetPill.setButtonText (p.apvts.state.getProperty ("presetName", "Inicial").toString().toUpperCase());
    tabs[0]->setToggleState (true, juce::dontSendNotification);
    showTab (0);
    setSize (1140, 790);
    startTimerHz (30);
}

OhRightChordsEditor::~OhRightChordsEditor() { setLookAndFeel (nullptr); }

void OhRightChordsEditor::SwitchToSynth::mouseDown (const juce::MouseEvent&)
{
    auto* prm = proc.apvts.getParameter ("preset");
    if ((int) proc.apvts.getRawParameterValue ("preset")->load() != kCustomSound)
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) kCustomSound));
}

void OhRightChordsEditor::showTab (int t)
{
    currentTab = t;
    tabs[(size_t) t]->setToggleState (true, juce::dontSendNotification);
    for (int i = 0; i < kTabs; ++i)
        for (auto* c : pages[i]) c->setVisible (i == t);
    repaint();
}

void OhRightChordsEditor::timerCallback()
{
    const int zt = proc.zoneType.load(), ze = proc.zoneExt.load();
    const bool keyOn = proc.apvts.getRawParameterValue ("keyOn")->load() > 0.5f;
    for (int i = 0; i < 8; ++i)
    {
        auto& t = *tiles[(size_t) i];
        const bool held = i < 4 ? ((zt >> i) & 1) != 0 : ((ze >> (i - 4)) & 1) != 0;
        const bool dim = i < 4 && keyOn;
        if (t.zoneHeld != held || t.dimmed != dim) { t.zoneHeld = held; t.dimmed = dim; t.repaint(); }
    }

    const auto name = proc.apvts.state.getProperty ("presetName", "Inicial").toString().toUpperCase();
    if (presetPill.getButtonText() != name) { presetPill.setButtonText (name); presetPill.repaint(); }

    juce::String sub = keyOn ? juce::String (noteName ((int) proc.apvts.getRawParameterValue ("keyRoot")->load())) + " "
                               + U (scales()[(size_t) proc.apvts.getRawParameterValue ("scale")->load()].name).toLowerCase()
                             : U ("apagado \xc2\xb7 crom\xc3\xa1tico");
    if (keyOnBtn.sub != sub) { keyOnBtn.sub = sub; keyOnBtn.repaint(); }

    static uint64_t lastLo = 0, lastHi = 0;
    const uint64_t lo = proc.dispNotesLo.load(), hi = proc.dispNotesHi.load();
    if (lo != lastLo || hi != lastHi) { lastLo = lo; lastHi = hi; keyboard.repaint(); }

    const bool synthOn = (int) proc.apvts.getRawParameterValue ("preset")->load() == kCustomSound;
    if (useSynthBtn.solid != synthOn) { useSynthBtn.solid = synthOn; useSynthBtn.repaint(); }
    if (circle.isVisible()) circle.tick();
}

void OhRightChordsEditor::sectionTitle (juce::Graphics& g, int x, int y, const juce::String& t)
{
    g.setColour (Col::ink.withAlpha (0.75f));
    g.setFont (sansFont (11.f, true, 0.16f));
    g.drawText (t, x, y, 500, 16, juce::Justification::centredLeft);
}

void OhRightChordsEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (Col::bgTop, 0, 0, Col::bgBot, (float) getWidth(), (float) getHeight(), false));
    g.fillAll();

    // título
    const auto f1 = sansFont (24.f, true, -0.01f);
    g.setColour (Col::ink);
    g.setFont (f1);
    g.drawSingleLineText ("OhRightChords", 40, 60);
    g.setColour (Col::grey);
    g.setFont (sansFont (12.5f, false, 0.02f));
    g.drawSingleLineText ("by ohrightclass", 40 + (int) textWidth (f1, "OhRightChords") + 12, 59);

    // panel principal
    auto pr = panelR.toFloat();
    juce::Path pp; pp.addRoundedRectangle (pr, 24.f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.06f), 24, { 0, 6 }).drawForPath (g, pp);
    g.setColour (Col::panel.withAlpha (0.92f));
    g.fillPath (pp);
    g.setColour (Col::border);
    g.strokePath (pp, juce::PathStrokeType (1.f));
    g.drawVerticalLine (contentR.getX(), pr.getY() + 1.f, pr.getBottom() - 1.f);

    // teclado
    auto kr = keyboard.getBounds().toFloat().expanded (10.f);
    juce::Path kp; kp.addRoundedRectangle (kr, 18.f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.05f), 18, { 0, 4 }).drawForPath (g, kp);
    g.setColour (Col::panel);
    g.fillPath (kp);
    g.setColour (Col::border);
    g.strokePath (kp, juce::PathStrokeType (1.f));

    const int x = contentR.getX() + 40, y = contentR.getY() + 30;
    switch (currentTab)
    {
        case 0:
        {
            sectionTitle (g, contentR.getX() + 30, tiles[0]->getY() - 26, U ("ACORDE \xc2\xb7 TIPO + EXTENSIONES"));
            g.setColour (Col::grey);
            g.setFont (sansFont (10.5f, true, 0.14f));
            g.drawText ("1 NOTA = 1 ACORDE", contentR.getRight() - 230, tiles[0]->getY() - 26, 200, 16, juce::Justification::centredRight);
            break;
        }
        case 1:
        {
            sectionTitle (g, x, y, U ("ESTILO \xc2\xb7 C\xc3\x93MO SE TOCA EL ACORDE"));
            g.setColour (Col::grey.darker (0.2f));
            g.setFont (sansFont (11.5f));
            g.drawFittedText (U ("Simple: manten\xc3\xa9 el tipo y despu\xc3\xa9s toc\xc3\xa1 la nota.\n"
                                 "Avanzado: toc\xc3\xa1 la nota y sum\xc3\xa1 el tipo mientras la manten\xc3\xa9s.\n"
                                 "Libre: como Avanzado, y al soltar el tipo vuelve a la nota sola."),
                              x + 400, contentR.getY() + 330, 360, 60, juce::Justification::topLeft, 3);
            break;
        }
        case 2: sectionTitle (g, x, y, U ("BAJO \xc2\xb7 SE SUMA SOLO DEBAJO DEL ACORDE")); break;
        case 3: sectionTitle (g, x, y, U ("SONIDO \xc2\xb7 SINTE INTERNO")); break;
        case 4:
            sectionTitle (g, x, y, U ("OSCILADORES"));
            sectionTitle (g, x, contentR.getY() + 300, U ("FILTRO"));
            break;
        case 5:
            sectionTitle (g, x, y, "ENVOLVENTE DE VOLUMEN");
            sectionTitle (g, x + 400, y, "ENVOLVENTE DEL FILTRO");
            sectionTitle (g, x, contentR.getY() + 190, U ("LFO \xc2\xb7 GLIDE"));
            sectionTitle (g, x + 400, contentR.getY() + 190, U ("GLIDE \xc2\xb7 LEADS"));
            sectionTitle (g, x, contentR.getY() + 350, U ("DELAY \xc2\xb7 AL TEMPO"));
            break;
        case 6:
        {
            sectionTitle (g, x, y, U ("TONALIDAD Y MIDI"));
            g.setColour (Col::grey.darker (0.2f));
            g.setFont (sansFont (12.5f));
            g.drawFittedText (U ("Con MODO TONALIDAD apagado el teclado es crom\xc3\xa1tico: arm\xc3\xa1s cualquier acorde con los casilleros.\n"
                                 "Prendido, cada tecla da el acorde de la escala elegida."),
                              x, contentR.getY() + 150, contentR.getWidth() - 80, 40, juce::Justification::topLeft, 2);
            break;
        }
        default: break;
    }
}

void OhRightChordsEditor::resized()
{
    // cabecera
    midiBtn.setBounds (974, 30, 130, 40);
    soundBtn.setBounds (834, 30, 130, 40);
    presetPill.setBounds (644, 30, 180, 40);

    int tx = 36;
    const int tw[kTabs] = { 92, 92, 76, 96, 82, 124, 118 };
    for (int i = 0; i < kTabs; ++i) { tabs[(size_t) i]->setBounds (tx, 92, tw[i], 38); tx += tw[i] + 10; }

    panelR = { 36, 146, 1068, 506 };
    contentR = { 300, 146, 804, 506 };
    browser.setBounds (36, 146, 264, 506);
    keyboard.setBounds (46, 674, 1048, 96);
    keyboard.setKeyWidth (1048.f / 36.f);

    const int cx = contentR.getCentreX();
    // INICIO
    circle.setBounds (cx - 165, contentR.getY() + 14, 330, 300);
    voicing.setBounds (contentR.getX() + 50, contentR.getY() + 70, 150, 186);
    transpose.setBounds (contentR.getRight() - 200, contentR.getY() + 70, 150, 186);
    keyOnBtn.setBounds (cx - 214, contentR.getY() + 322, 220, 52);
    zoneBtn.setBounds (cx + 16, contentR.getY() + 322, 170, 52);
    const int tileW = (contentR.getWidth() - 60 - 7 * 10) / 8;
    for (int i = 0; i < 8; ++i)
        tiles[(size_t) i]->setBounds (contentR.getX() + 30 + i * (tileW + 10), contentR.getY() + 422, tileW, 62);

    const int x = contentR.getX() + 40, y = contentR.getY() + 70;
    // ESTILO
    style.setBounds (x, y, 200, 56);
    rate.setBounds (x + 220, y, 120, 56);
    pattern.setBounds (x + 360, y, 200, 56);
    speed.setBounds (x, y + 110, 150, 186);
    octave.setBounds (x + 190, y + 110, 150, 186);
    playStyle.setBounds (x + 400, y + 130, 230, 56);
    secretBtn.setBounds (x + 400, y + 210, 230, 40);
    // BAJO
    bassMode.setBounds (x, y, 220, 56);
    bassOct.setBounds (x, y + 110, 150, 186);
    bassVol.setBounds (x + 190, y + 110, 150, 186);
    // SONIDO
    sound.setBounds (x, y, 240, 56);
    Knob* sk[6] = { &tone, &attack, &release, &chorus, &reverb, &volume };
    const int kw = (contentR.getWidth() - 80) / 6;
    for (int i = 0; i < 6; ++i) sk[i]->setBounds (x + i * kw, y + 110, kw, kw + 36);
    // SINTE
    {
        const int top = contentR.getY() + 56, kw2 = 84, kh = 120, gap = 94;
        w1.setBounds (x, top, 130, 56);
        w2.setBounds (x + 150, top, 130, 56);
        useSynthBtn.setBounds (contentR.getRight() - 170, contentR.getY() + 22, 130, 36);
        Knob* r1[4] = { &o1, &o2, &semi, &fine };
        for (int i = 0; i < 4; ++i) r1[i]->setBounds (x + 310 + i * gap, top - 6, kw2, kh);
        Knob* r2[7] = { &mix, &sub, &noise, &uni, &det, &fm, &level };
        for (int i = 0; i < 7; ++i) r2[i]->setBounds (x + i * gap, top + 120, kw2, kh);
        const int ftop = contentR.getY() + 330;
        ftype.setBounds (x, ftop + 6, 150, 56);
        Knob* r3[4] = { &cut, &res, &drive, &fenv };
        for (int i = 0; i < 4; ++i) r3[i]->setBounds (x + 180 + i * gap, ftop, kw2, kh);
    }
    // MOVIMIENTO
    {
        const int kw2 = 84, kh = 120, gap = 90, top = contentR.getY() + 54;
        Knob* ae[4] = { &aa, &ad, &as, &ar };
        Knob* fe[4] = { &fa, &fd, &fs, &fr };
        for (int i = 0; i < 4; ++i) { ae[i]->setBounds (x + i * gap, top, kw2, kh); fe[i]->setBounds (x + 400 + i * gap, top, kw2, kh); }
        const int t2 = contentR.getY() + 214;
        ltgt.setBounds (x, t2 + 6, 140, 56);
        lrate.setBounds (x + 160, t2, kw2, kh);
        ldepth.setBounds (x + 250, t2, kw2, kh);
        monoBtn.setBounds (x + 400, t2 + 26, 110, 38);
        glide.setBounds (x + 530, t2, kw2, kh);
        const int t3 = contentR.getY() + 374;
        dlyTime.setBounds (x, t3 + 6, 140, 56);
        dlyMix.setBounds (x + 160, t3, kw2, kh);
        dlyFb.setBounds (x + 250, t3, kw2, kh);
    }
    // TONALIDAD
    keyRoot.setBounds (x, y, 110, 56);
    scale.setBounds (x + 130, y, 220, 56);
    chCh.setBounds (x, y + 140, 150, 186);
    chBass.setBounds (x + 190, y + 140, 150, 186);
}
