#pragma once
#include "PluginProcessor.h"
#include "Inspire.h"

// Estética "esquema": grafito, trazo fino, corchetes y verde lima
namespace Sx
{
    // papel blanco, tinta negra y un azul eléctrico como acento
    const juce::Colour bg    { 0xFFF3F4F1 };
    const juce::Colour line  { 0xFF2B2C2A };
    const juce::Colour dim   { 0xFF7D7E79 };
    const juce::Colour text  { 0xFF1D1E1C };
    const juce::Colour lime  { 0xFF2F45FF };   // acento (texto y rellenos)
    const juce::Colour dark  { 0xFFFFFFFF };   // tinta sobre rellenos de acento o de texto
    const juce::Colour limeFill { 0xFFDDE2FF };
    const juce::Colour warm  { 0xFFD2561E };   // "sorpresa"
    const juce::Colour keyBlack { 0xFF262725 };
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
    PadButton (const juce::String& t, int idx) : juce::Button (t), index (idx) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (int, bool)> onHold;   // (botón, apretado)
    std::function<void (int)> onLearnClick;
    int index;
    bool lit = false, zoneHeld = false, dimmed = false, hint = false, learning = false, learnTarget = false;
    juce::String keyName;
};

class DotToggle : public juce::Button
{
public:
    explicit DotToggle (const juce::String& t) : juce::Button (t) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// tarjeta de sugerencia: se toca, se escucha y se arrastra a la toma
class SuggestionCard : public juce::Component
{
public:
    SuggestionCard() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    ohr::Suggestion sug;
    std::vector<int> notes;
    bool selected = false, valid = false;
    std::function<void (SuggestionCard&)> onPick;
};

// pantalla principal: acorde que suena + qué puede seguir
class ChordScreen : public juce::Component
{
public:
    explicit ChordScreen (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void tick();
    std::vector<int> notesFor (int rootPc, int mask, int ext) const;
    std::array<SuggestionCard, 9> cards;
    std::function<void (const ohr::Suggestion*)> onSelect;
    const ohr::Suggestion* selected() const;
    ohr::KeyGuess key() const;
    std::vector<int> lastNotes;
private:
    juce::Rectangle<int> nameArea() const { return { 14, 30, 300, 170 }; }
    juce::Rectangle<int> exportArea() const { return { 14, getHeight() - 28, 170, 20 }; }
    juce::Rectangle<int> fixArea() const;
    juce::Rectangle<int> keyArea() const { return { 344, 4, 360, 26 }; }
    void chooseKey();
    void refreshSuggestions();
    OhRightChordsProcessor& proc;
    ohr::KeyTracker tracker;
    int lastRoot = -2; uint32_t lastMask = 0; int selIndex = -1;
    int guideRoot = -1; uint32_t guideMask = 0;
    bool hasChosen = false; ohr::Suggestion chosen; std::vector<int> chosenNotes;
    juce::String lastSig;
    bool dragging = false;
};

// la toma: línea de tiempo de compases donde caen los acordes
class TakeStrip : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget
{
public:
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragEnter (const juce::StringArray& f, int x, int y) override { fileDragMove (f, x, y); }
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override { dropBeat = -1; repaint(); }
    void filesDropped (const juce::StringArray&, int x, int y) override;
    static int movingIndex;
    explicit TakeStrip (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails& d) override { itemDragMove (d); }
    void itemDragMove (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override { dropBeat = -1; repaint(); }
    void itemDropped (const SourceDetails&) override;
    void tick();
    Bracket recBtn { U ("\xe2\x97\x8f grabar"), 12.f }, clearBtn { "borrar", 12.f }, exportBtn { "arrastrar toma", 12.f };
    Bracket moodBtn { "oscuro", 12.f }, barsBtn { "4 compases", 12.f }, rollBtn { "dado", 12.f }, varyBtn { "variar", 12.f },
            undoBtn { "deshacer", 12.f }, playBtn { U ("\xe2\x96\xb6 escuchar"), 12.f }, loopBtn { "loop", 12.f };
    std::function<ohr::KeyGuess()> getKey;
    void testRoll (int m, int b, bool lockSecond) { mood = m; barCount = b; refreshLabels(); roll(); std::vector<TakeChord> t; { const juce::ScopedLock sl (proc.takeLock); t = proc.take; } if (lockSecond && t.size() > 1) { t[1].locked = true; proc.setTake (t); } }
private:
    juce::Rectangle<float> lane() const { return { 0.f, 30.f, (float) getWidth(), (float) getHeight() - 30.f }; }
    double bars() const;
    double beatAt (float x) const;
    int chordAt (juce::Point<int>) const;
    OhRightChordsProcessor& proc;
    std::vector<TakeChord> view;
    int lastVersion = -1;
    double dropBeat = -1, playBeat = -1;
    bool exporting = false;
    int mood = 0, barCount = 4;
    ohr::Inspirer inspirer;
    std::vector<TakeChord> undo;
    void roll();
    void vary();
    void play();
    void refreshLabels();
    juce::Rectangle<float> lockArea (const TakeChord&) const;
    std::vector<ohr::GenChord> toGen() const;
    void fromGen (const std::vector<ohr::GenChord>&);
};

// selector de preset en la cabecera: < nombre >
class PresetNav : public juce::Component
{
public:
    explicit PresetNav (OhRightChordsProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void step (int dir);
    OhRightChordsProcessor& proc;
    Bracket prev { "<" }, next { ">" };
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
    std::vector<std::pair<int, juce::Colour>> dots; // sugerencias marcadas en el piano
private:
    void drawDot (int note, juce::Graphics&, juce::Rectangle<float>);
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
    void paintContent (juce::Graphics&);
    void layoutContent();
    void showPage (int p);
    void testDrop (const juce::String& path, int x) { takeStrip.filesDropped ({ path }, x, 60); }
    void testRoll (int m, int b) { takeStrip.testRoll (m, b, true); }
    void selectFirstSuggestion() { for (auto& c : chordScreen.cards) if (c.valid) { c.onPick (c); break; } }
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&, juce::StringArray& files, bool& canMove) override;

private:
    struct Canvas : juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    } content;
    static constexpr int kW = 1100, kH = 728;
    void applyHints (const ohr::Suggestion*);
    void updateKeyNames();
    int uiMask = 0, uiExt = 0, lastMapVersion = -1;
    ChoicePopup soundSel;
    void timerCallback() override;
    void buildTexture();
    void label (juce::Graphics&, int x, int y, const juce::String&);
    void syncStyle();

    OhRightChordsProcessor& proc;
    SchemLookAndFeel lnf;
    juce::Image texture;
    int page = 0;
    std::vector<juce::Component*> pages[4];
    void layoutPage();

    Bracket tabTocar { "tocar" }, tabSinte { "sinte" }, settingsBtn { "ajustes" }, backBtn { "volver" }, learnBtn { "mapear a mi midi", 11.f };
    PresetNav presetNav;
    TakeStrip takeStrip;
    bool learning = false;
    int lastMemMask = -1, lastMemExt = -1;
    DotToggle soundDot { "sonido" }, midiDot { "midi out" }, regDot { "registro fijo" };
    Bracket viewBtn { "vista simple" };
    PresetList presets;
    ChordScreen chordScreen;
    SynthScreen synthScreen;

    // tocar
    std::array<std::unique_ptr<PadButton>, 8> pads;
    Bracket zoneBtn { "teclas de botones", 11.f }, secretBtn { "acordes secretos", 11.f }, latchBtn { "memoria", 11.f },
            keyOnBtn { "tonalidad", 11.f }, twoOct { "2 oct", 11.f };
    ChoicePopup keyRoot, scale, delayTime;
    ChoiceRow styleRow, rateRow, patternRow, bassRow, playRow;
    Dial voicing, transpose, octave, volume, speed, chorus, delay, repeat, reverb, tone, attack, release, bassOct, bassVol;

    // sinte
    ChoiceRow wave1, wave2, ftype, lfoDest;
    Bracket monoBtn { "mono" };
    Dial o1, o2, semi, fine, mix, sub, noise, uni, det, fm, glide, level, cut, res, drive, fenv, lrate, ldepth;
    Dial wowD, crushD, penvD, pdecD, kdecD;
    std::array<std::unique_ptr<juce::Slider>, 8> envSliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> envAtts;
    LfoView lfo;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;
    SchemKeyboard keyboard;
    std::unique_ptr<SchemKeyboard> octaveKb;
    int lastDispRoot = -2; uint32_t lastDispMask = 0;

    struct SwitchToSynth : juce::MouseListener
    {
        explicit SwitchToSynth (OhRightChordsProcessor& p) : proc (p) {}
        void mouseDown (const juce::MouseEvent&) override;
        OhRightChordsProcessor& proc;
    } switcher { proc };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OhRightChordsEditor)
};
