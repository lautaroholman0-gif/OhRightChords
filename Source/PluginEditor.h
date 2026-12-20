#pragma once
#include "PluginProcessor.h"

// Estética "esquema": grafito, trazo fino, corchetes y verde lima
namespace Sx
{
    const juce::Colour bg    { 0xFF3A3B39 };
    const juce::Colour line  { 0xFF969792 };
    const juce::Colour dim   { 0xFF686965 };
    const juce::Colour text  { 0xFFB2B3AD };
    const juce::Colour lime  { 0xFFD6E296 };
    const juce::Colour dark  { 0xFF282927 };
    const juce::Colour limeFill { 0xFF4E5242 };
}

juce::Font monoFont (float h, bool bold = false);
juce::Font tallFont (float h, bool thin = false);

class SchemLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SchemLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu, const juce::String& text, const juce::String& shortcut,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    juce::Font getPopupMenuFont() override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    juce::Font getAlertWindowTitleFont() override;
    juce::Font getAlertWindowMessageFont() override;
};

// [ etiqueta ] — invertida cuando está activa
class Bracket : public juce::Button
{
public:
    enum Kind { Text, Wave, Fraction };
    Bracket (const juce::String& t, float size = 12.f, Kind k = Text) : juce::Button (t), fontSize (size), kind (k) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    int idealWidth() const;
    float fontSize;
    Kind kind;
    int wave = 0;
    juce::String num, den;
};

// fila de opciones atada a un parámetro de elección
class ChoiceRow : public juce::Component
{
public:
    ChoiceRow (juce::AudioProcessorValueTreeState&, const juce::String& id, juce::StringArray labels,
               float size = 12.f, Bracket::Kind kind = Bracket::Text, std::vector<int> values = {});
    void resized() override;
    int idealWidth() const;
    std::vector<std::unique_ptr<Bracket>> buttons;
    int gap = 4;
    int current = 0;
    std::function<void()> onChange;
    void select (int uiIndex);
private:
    void update (float v);
    std::vector<int> values;
    std::unique_ptr<juce::ParameterAttachment> att;
};

// [ valor ] que abre un menú con las opciones del parámetro
class ChoicePopup : public juce::Component
{
public:
    ChoicePopup (juce::AudioProcessorValueTreeState&, const juce::String& id, float size = 12.f, bool lower = true);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int idealWidth() const;
    juce::String prefix;
    std::function<void()> onUserChange;
private:
    juce::AudioParameterChoice* choice;
    float fontSize; bool lower;
    std::unique_ptr<juce::ParameterAttachment> att;
};

class Dial : public juce::Component
{
public:
    Dial (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::Slider slider;
private:
    juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class PadButton : public juce::Button
{
public:
    explicit PadButton (const juce::String& t) : juce::Button (t) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool zoneHeld = false, dimmed = false;
};

class DotToggle : public juce::Button
{
public:
    explicit DotToggle (const juce::String& t) : juce::Button (t) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// pantalla de la página Tocar: el acorde
class ChordScreen : public juce::Component
{
public:
    explicit ChordScreen (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void tick();
    ChoicePopup sound;
private:
    juce::Rectangle<int> dragArea() const;
    OhRightChordsProcessor& proc;
    std::vector<int> lastNotes;
    bool dragging = false;
};

// pantalla de la página Sinte: filtro y envolventes
class SynthScreen : public juce::Component
{
public:
    explicit SynthScreen (OhRightChordsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    OhRightChordsProcessor& proc;
};

class LfoView : public juce::Component
{
public:
    explicit LfoView (OhRightChordsProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
private:
    OhRightChordsProcessor& proc;
};

class PresetList : public juce::Component
{
public:
    explicit PresetList (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static juce::File userFolder();
private:
    struct Entry { juce::String name; int factory; juce::File file; };
    std::vector<Entry> entries();
    void load (const Entry&);
    void step (int dir);
    void save();
    void remove (const Entry&);
    int visibleRows() const;
    OhRightChordsProcessor& proc;
    Bracket prev { "<" }, next { ">" }, saveBtn { "guardar" };
    int scroll = 0;
    static constexpr int rowH = 19, top = 24;
    std::unique_ptr<juce::AlertWindow> dialog;
};

class SchemKeyboard : public juce::MidiKeyboardComponent
{
public:
    explicit SchemKeyboard (OhRightChordsProcessor& p)
        : juce::MidiKeyboardComponent (p.keyboardState, horizontalKeyboard), proc (p) {}
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour, juce::Colour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float>, bool down, bool over, juce::Colour) override;
private:
    bool lit (int note) const;
    bool inZone (int note) const;
    OhRightChordsProcessor& proc;
};

class OhRightChordsEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit OhRightChordsEditor (OhRightChordsProcessor&);
    ~OhRightChordsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showPage (int p);

private:
    void timerCallback() override;
    void buildTexture();
    void label (juce::Graphics&, int x, int y, const juce::String&);
    void syncStyle();

    OhRightChordsProcessor& proc;
    SchemLookAndFeel lnf;
    juce::Image texture;
    int page = 0;
    std::vector<juce::Component*> pages[2];

    Bracket tabTocar { "tocar" }, tabSinte { "sinte" };
    DotToggle soundDot { "sonido" }, midiDot { "midi out" };
    PresetList presets;
    ChordScreen chordScreen;
    SynthScreen synthScreen;

    // tocar
    std::array<std::unique_ptr<PadButton>, 8> pads;
    Bracket zoneBtn { "zona", 10.f }, secretBtn { "secretos", 10.f }, keyOnBtn { "tonalidad", 11.f }, twoOct { "2 oct", 11.f };
    ChoicePopup keyRoot, scale, delayTime;
    ChoiceRow styleRow, rateRow, patternRow, bassRow, playRow;
    Dial voicing, transpose, octave, volume, speed, chorus, delay, repeat, reverb, tone, attack, release, bassOct, bassVol;

    // sinte
    ChoiceRow wave1, wave2, ftype, lfoDest;
    Bracket monoBtn { "mono" };
    Dial o1, o2, semi, fine, mix, sub, noise, uni, det, fm, glide, level, cut, res, drive, fenv, lrate, ldepth;
    std::array<std::unique_ptr<juce::Slider>, 8> envSliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> envAtts;
    LfoView lfo;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;
    SchemKeyboard keyboard;

    struct SwitchToSynth : juce::MouseListener
    {
        explicit SwitchToSynth (OhRightChordsProcessor& p) : proc (p) {}
        void mouseDown (const juce::MouseEvent&) override;
        OhRightChordsProcessor& proc;
    } switcher { proc };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OhRightChordsEditor)
};
