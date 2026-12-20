#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "ChordEngine.h"
#include "SynthEngine.h"
#include "Patches.h"

inline juce::String U (const char* utf8) { return juce::String::fromUTF8 (utf8); }

namespace ID
{
    // botones de acorde
    static const char* types[4] = { "dim", "min", "maj", "sus" };
    static const char* exts[4]  = { "ext6", "extm7", "extM7", "ext9" };
}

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

    static constexpr int kZoneLow = 36, kZoneHigh = 48; // C1..C2 (nombres de Ableton)

private:
    struct Params
    {
        int typeMask = 0; uint8_t ext = 0; int playStyle = 0; bool secret = true;
        bool keyOn = false; int keyRoot = 0, scale = 0;
        int voicing = 0, octave = 0, transpose = 0;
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
    };

    Params readParams() const;
    void startChord (int note, int vel, juce::int64 t, const Params& p);
    void stopChord (int note, juce::int64 t, const Params& p);
    void stopAll (juce::int64 t);
    void retriggerAll (juce::int64 t, const Params& p);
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

    int heldZoneMask = 0; uint8_t heldZoneExt = 0;
    int lastUiMask = -1; int lastUiExt = -1;
    std::array<bool, 13> zoneDown {};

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
