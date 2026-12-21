#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "ChordEngine.h"
#include "SynthEngine.h"
#include "Patches.h"
#include "ChordGuide.h"
#include <map>

inline juce::String U (const char* utf8) { return juce::String::fromUTF8 (utf8); }

namespace ID
{
    // botones de acorde
    static const char* types[4] = { "dim", "min", "maj", "sus" };
    static const char* exts[4]  = { "ext6", "extm7", "extM7", "ext9" };
}

// un acorde dentro de la toma (tiempos en negras desde el inicio de la toma)
struct TakeChord { double start = 0, len = 4; std::vector<int> notes; juce::String name; int recId = 0; bool locked = false; int rootPc = -1, mask = 0, ext = 0; };

class OhRightChordsProcessor : public juce::AudioProcessor
{
public:
    OhRightChordsProcessor();
    ~OhRightChordsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "OhRightChords"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) ohr::patches().size(); }
    int getCurrentProgram() override { return currentPatch; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int i) override { return U (ohr::patches()[(size_t) juce::jlimit (0, getNumPrograms() - 1, i)].name); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // ---- lo que lee el display (escribe el hilo de audio) ----
    std::atomic<int> dispRoot { -1 };
    std::atomic<uint32_t> dispMask { 0 };
    std::atomic<bool> dispHeld { false };
    std::atomic<uint64_t> dispNotesLo { 0 }, dispNotesHi { 0 };
    std::atomic<int> zoneType { 0 }; // máscara de tipos apretados en la zona
    std::atomic<int> zoneExt { 0 };
    std::atomic<int> memMaskOut { 0 }, memExtOut { 0 };      // acorde en memoria (lo que se ve prendido)
    std::atomic<int> uiHeldMask { 0 }, uiHeldExt { 0 };      // botones apretados en pantalla
    std::array<std::atomic<int>, 8> noteMap;                 // tecla/pad de cada botón
    std::array<std::atomic<int>, 8> ccMap;                   // o un CC (pads en modo CC, botones)
    std::atomic<int> learnTarget { -1 };
    std::atomic<int> mapVersion { 0 };

    static constexpr int kZoneLow = 36, kZoneHigh = 48; // C1..C2 (nombres de Ableton)

    // ---- grabador de toma ----
    std::atomic<bool> recArmed { false };
    std::atomic<double> hostBeat { -1.0 };
    juce::CriticalSection takeLock;
    std::vector<TakeChord> take;           // protegido por takeLock
    std::atomic<int> takeVersion { 0 };
    void takeAdd (TakeChord c);
    void takeRemove (int index);
    void takeClear();
    juce::File takeToMidiFile();

    // ---- escuchar un acorde (sugerencias, toma) ----
    void preview (const std::vector<int>& notes);
    // escuchar la toma entera una vez
    std::atomic<int> playCmd { 0 };
    std::atomic<bool> playWanted { false };
    std::atomic<double> playBeatOut { -1.0 };
    std::atomic<bool> loopOn { false };
    std::atomic<int> loopBars { 4 };
    std::atomic<double> loopLenOut { 16.0 };
    void setTake (const std::vector<TakeChord>& t) { const juce::ScopedLock sl (takeLock); take = t; openChords.clear(); ++takeVersion; }

private:
    struct Params
    {
        int typeMask = 0; uint8_t ext = 0; int playStyle = 0; bool secret = true, latch = true;
        bool keyOn = false; int keyRoot = 0, scale = 0;
        int voicing = 0, octave = 0, transpose = 0;
        bool fixReg = true;
        int style = 0; float speed = 0.5f; int rate = 3; int pattern = 0;
        int bassMode = 0, bassOct = 1;
        int chCh = 1, chBass = 3;
        bool zone = true, sound = true, midiOut = true;
    };
    struct ActiveChord
    {
        int id = 0, input = -1, velocity = 100;
        std::vector<int> notes;  // notas planeadas (para estilos de una sola pasada)
        std::vector<int> arpNotes;
        int bass = -1;
    };
    struct Pending
    {
        juce::int64 time; int chordId; bool on; int ch; int note; juce::uint8 vel; bool isArp; bool isBass;
        bool isPreview = false;
        bool isPlay = false; // de la toma (escuchar / loop)
    };
    struct RecEvent { double beat; int note; bool on; int id; bool loop; };
    juce::AbstractFifo recFifo { 4096 };
    std::array<RecEvent, 4096> recBuf {};
    void pushRec (double beat, int note, bool on, int id);
    void schedulePass (juce::int64 from, int ch);
    bool recLoopNow = false;
    double loopLenNow = 16.0;
    void drainRecorder();
    void removeOverlaps (size_t keep);
    struct Drainer : juce::Timer
    {
        explicit Drainer (OhRightChordsProcessor& o) : owner (o) {}
        void timerCallback() override { owner.drainRecorder(); }
        OhRightChordsProcessor& owner;
    } drainer { *this };
    std::map<int, std::pair<double, std::vector<int>>> openChords; // id del acorde -> (inicio, notas sonando)
    double takeOrigin = -1;
    double blockBeat = 0, beatsPerSample = 0, internalBeat = 0;
    std::array<std::atomic<int>, 12> previewNotes {};
    std::atomic<int> previewCount { 0 }, previewSeq { 0 };
    int lastPreviewSeq = 0, lastPlayCmd = 0;
    bool ccDown[8] {};
    juce::int64 playStart = -1, playEnd = 0;
    double playSpb = 24000.0;
    std::vector<int> previewSounding;

    Params readParams() const;
    void startChord (int note, int vel, juce::int64 t, const Params& p);
    void stopChord (int note, juce::int64 t, const Params& p);
    void stopAll (juce::int64 t);
    void retriggerAll (juce::int64 t, const Params& p);
    void heldChanged (juce::int64 t, const Params& p, bool pressed);
    void advanceArp (juce::int64 until, const Params& p);
    void setArpSource (const Params& p, juce::int64 t);
    double samplesPerStep (const Params& p) const;
    void dispatch (juce::int64 blockStart, int numSamples, juce::MidiBuffer& out, juce::MidiBuffer& chordsMidi, juce::MidiBuffer& bassMidi);
    void publishSounding();

    std::vector<ActiveChord> active;
    std::vector<Pending> pending;
    int nextId = 1;
    int currentPatch = 0;
    juce::int64 sampleCounter = 0;
    double sr = 44100.0, bpm = 120.0;

    int keyHeldMask = 0, keyHeldExt = 0, uiMaskNow = 0, uiExtNow = 0;
    int memMask = 1 << ohr::kMaj, memExt = 0, comboTypes = 0, comboExt = 0;
    bool combo = false;
    int lastParamMask = -1, lastParamExt = -1;
    std::array<bool, 8> btnDown {};

    // arpegiador
    bool arpOn = false; int arpChordId = 0; std::vector<int> arpSeq; int arpIdx = 0; int arpDir = 1;
    juce::int64 arpNext = 0;
    int lastStyle = 0;

    std::array<std::array<int, 128>, 17> refCount {};
    juce::Random rng;

    // sonido
    ohr::SynthShared shared;
    juce::Synthesiser chordSynth, bassSynth, monoSynth;
    bool lastMono = false;
    juce::AudioBuffer<float> delayBuf;
    int delayPos = 0;
    juce::SmoothedValue<float> delayTime;
    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    juce::AudioBuffer<float> bassBuf;
    juce::SmoothedValue<float> outGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OhRightChordsProcessor)
};
