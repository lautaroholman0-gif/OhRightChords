#pragma once
#include "PluginProcessor.h"

// Estética OhRightVox: gris claro, blanco, negro y dorado
namespace Col
{
    const juce::Colour bgTop  { 0xFFF5F5F6 };
    const juce::Colour bgBot  { 0xFFE6E6E9 };
    const juce::Colour panel  { 0xFFFFFFFF };
    const juce::Colour border { 0xFFE1E1E5 };
    const juce::Colour ink    { 0xFF141416 };
    const juce::Colour grey   { 0xFF8E8E94 };
    const juce::Colour light  { 0xFFEDEDF0 };
    const juce::Colour gold   { 0xFFB38C55 };
}

juce::Font sansFont (float h, bool bold = false, float kern = 0.f);
juce::Font monoFont (float h, bool bold = false);

class OhLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OhLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Font getPopupMenuFont() override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// Píldora: Plain (blanca), Black (negra cuando está activa), Gold (dorada con punto)
class Pill : public juce::Button
{
public:
    enum Style { Plain, Black, Gold };
    Pill (const juce::String& t, Style s, bool toggles = true) : juce::Button (t), style (s) { setClickingTogglesState (toggles); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Style style;
    juce::String sub;
    bool solid = false; // siempre pintada como activa (botón GUARDAR)
};

// Casillero tipo "cadena" del OhRightVox para DIM / MIN / ... / 9
class Tile : public juce::Button
{
public:
    Tile (int number, const juce::String& t) : juce::Button (t), num (number) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    int num;
    bool zoneHeld = false, dimmed = false;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class LabeledCombo : public juce::Component
{
public:
    LabeledCombo (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::ComboBox box;
private:
    juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// Círculo central con halo de puntos: muestra el acorde
class ChordCircle : public juce::Component
{
public:
    explicit ChordCircle (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void tick();
private:
    OhRightChordsProcessor& proc;
    juce::Image halo;
    float pulse = 0.f;
    int lastRoot = -2; uint32_t lastMask = 0;
};

class OhKeyboard : public juce::MidiKeyboardComponent
{
public:
    OhKeyboard (OhRightChordsProcessor& p)
        : juce::MidiKeyboardComponent (p.keyboardState, horizontalKeyboard), proc (p) {}
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour, juce::Colour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour) override;
    bool sounding (int note) const;
private:
    OhRightChordsProcessor& proc;
};

// Lista de presets (de fábrica + míos) con buscador, GUARDAR y BORRAR
class PresetBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PresetBrowser (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    std::function<void()> onPresetLoaded;

    static juce::File userFolder();

private:
    struct Row { bool header; juce::String text; int factory; juce::File file; };
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void save();
    void remove();

    OhRightChordsProcessor& proc;
    juce::TextEditor search;
    juce::ListBox list { "presets", this };
    Pill saveBtn { "GUARDAR", Pill::Black, false }, deleteBtn { "BORRAR", Pill::Plain, false };
    std::vector<Row> rows;
    int total = 0;
    std::unique_ptr<juce::AlertWindow> dialog;
};

class OhRightChordsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OhRightChordsEditor (OhRightChordsProcessor&);
    ~OhRightChordsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    void showTab (int t);

private:
    void timerCallback() override;
    void sectionTitle (juce::Graphics&, int x, int y, const juce::String&);

    OhRightChordsProcessor& proc;
    OhLookAndFeel lnf;

    static constexpr int kTabs = 7;
    std::array<std::unique_ptr<Pill>, kTabs> tabs;
    int currentTab = 0;
    std::vector<juce::Component*> pages[kTabs];

    Pill presetPill { "", Pill::Plain, false }, soundBtn { "SONIDO", Pill::Gold }, midiBtn { "MIDI OUT", Pill::Gold };
    Pill keyOnBtn { "MODO TONALIDAD", Pill::Gold }, zoneBtn { U ("ZONA C1\xe2\x80\x93" "C2"), Pill::Black };

    std::array<std::unique_ptr<Tile>, 8> tiles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;

    LabeledCombo keyRoot, scale, sound, style, rate, pattern, bassMode, playStyle;
    Pill secretBtn { "ACORDES SECRETOS", Pill::Gold };
    // sinte propio
    LabeledCombo w1, w2, ftype, ltgt, dlyTime;
    Knob o1, o2, semi, fine, mix, sub, noise, uni, det, fm, level, cut, res, drive, fenv,
         aa, ad, as, ar, fa, fd, fs, fr, lrate, ldepth, glide, dlyMix, dlyFb;
    Pill monoBtn { "MONO", Pill::Black }, useSynthBtn { "MI SINTE", Pill::Gold, false };
    struct SwitchToSynth : juce::MouseListener
    {
        explicit SwitchToSynth (OhRightChordsProcessor& p) : proc (p) {}
        void mouseDown (const juce::MouseEvent&) override;
        OhRightChordsProcessor& proc;
    } switcher { proc };
    Knob voicing, transpose, octave, speed, bassOct, bassVol, chCh, chBass, tone, attack, release, chorus, reverb, volume;
    ChordCircle circle;
    PresetBrowser browser;
    OhKeyboard keyboard;

    juce::Rectangle<int> panelR, contentR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OhRightChordsEditor)
};
