#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ohr;

static const int kZoneMap[13] = {
    // nota relativa a C1 -> 0..3 tipo, 10..13 extensión, -1 nada (teclas negras)
    kDim, -1, kMin, -1, kMaj, kSus, -1, 10 + kExt6, -1, 10 + kExtm7, -1, 10 + kExtM7, 10 + kExt9
};

juce::AudioProcessorValueTreeState::ParameterLayout OhRightChordsProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto pid = [] (const char* id) { return ParameterID { id, 1 }; };

    const char* typeNames[4] = { "Dim", "Min", "Maj", "Sus" };
    const char* extNames[4]  = { "6", "m7", "M7", "9" };
    for (int i = 0; i < 4; ++i) ps.push_back (std::make_unique<AudioParameterBool> (pid (ID::types[i]), typeNames[i], i == 2));
    for (int i = 0; i < 4; ++i) ps.push_back (std::make_unique<AudioParameterBool> (pid (ID::exts[i]), extNames[i], false));

    StringArray keys; for (int i = 0; i < 12; ++i) keys.add (noteName (i));
    StringArray scs; for (auto& s : scales()) scs.add (U (s.name));
    ps.push_back (std::make_unique<AudioParameterBool> (pid ("keyOn"), "Tonalidad", false));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("keyRoot"), "Tono", keys, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("scale"), "Escala", scs, 1));

    ps.push_back (std::make_unique<AudioParameterInt> (pid ("voicing"), "Voicing", -6, 6, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("octave"), "Octava", -2, 2, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("transpose"), "Transponer", -12, 12, 0));

    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("style"), "Estilo",
        StringArray { "Normal", "Strum", "Strum 2 oct", "Slop", "Arpegio", "Arpegio 2 oct", "Harp" }, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("speed"), "Velocidad", 0.f, 1.f, 0.4f));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("rate"), "Ritmo",
        StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("pattern"), U ("Patr\xc3\xb3n"),
        StringArray { "Arriba", "Abajo", "Arriba y abajo", "Al azar" }, 0));

    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("bassMode"), "Bajo",
        StringArray { "Apagado", U ("Ra\xc3\xadz"), "Nota tocada" }, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("bassOct"), "Octava bajo", 1, 3, 1));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("bassVol"), "Vol. bajo", 0.f, 1.f, 0.7f));

    ps.push_back (std::make_unique<AudioParameterInt> (pid ("chCh"), "Canal acordes", 1, 16, 1));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("chBass"), "Canal bajo", 1, 16, 3));
    ps.push_back (std::make_unique<AudioParameterBool> (pid ("zone"), "Zona de control", true));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("playStyle"), "Botones", StringArray { "Simple", "Avanzado", "Libre" }, 0));
    ps.push_back (std::make_unique<AudioParameterBool> (pid ("secret"), "Acordes secretos", true));
    ps.push_back (std::make_unique<AudioParameterBool> (pid ("sound"), "Sonido", true));
    ps.push_back (std::make_unique<AudioParameterBool> (pid ("midiOut"), "MIDI out", true));

    StringArray pr; for (auto& p : presets()) pr.add (U (p.name));
    pr.add ("Mi sinte");

    // ---- sinte propio ----
    StringArray waves { "Sierra", "Cuadrada", "Seno", U ("Tri\xc3\xa1ngulo"), "Pulso" };
    auto timeR = NormalisableRange<float> (0.f, 5.f, 0.f, 0.35f);
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("s_w1"), "Onda 1", waves, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("s_o1"), "Octava 1", -2, 2, 0));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("s_w2"), "Onda 2", waves, 1));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("s_o2"), "Octava 2", -2, 2, 0));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("s_semi"), "Semitonos 2", -12, 12, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fine"), "Fino 2", -50.f, 50.f, 7.f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_mix"), "Mezcla osc", 0.f, 1.f, 0.4f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_sub"), "Sub", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_noise"), "Ruido", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterInt> (pid ("s_uni"), "Unison", 1, 7, 3));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_det"), "Detune", 0.f, 1.f, 0.25f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fm"), "FM", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("s_ftype"), "Filtro", StringArray { "Pasabajos", "Pasaaltos", "Pasabanda" }, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_cut"), "Corte", NormalisableRange<float> (20.f, 20000.f, 0.f, 0.25f), 2500.f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_res"), "Resonancia", 0.f, 1.f, 0.2f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_drive"), "Drive", 0.f, 1.f, 0.1f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fenv"), "Env filtro", -1.f, 1.f, 0.3f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_aa"), "Ataque vol", timeR, 0.005f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_ad"), "Decay vol", timeR, 0.6f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_as"), "Sustain vol", 0.f, 1.f, 0.8f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_ar"), "Soltar vol", timeR, 0.3f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fa"), "Ataque filtro", timeR, 0.005f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fd"), "Decay filtro", timeR, 0.5f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fs"), "Sustain filtro", 0.f, 1.f, 0.3f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_fr"), "Soltar filtro", timeR, 0.4f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_lrate"), "LFO velocidad", NormalisableRange<float> (0.05f, 20.f, 0.f, 0.4f), 5.f));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("s_ltgt"), "LFO destino", StringArray { U ("Afinaci\xc3\xb3n"), "Filtro", "Volumen" }, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_ldepth"), "LFO cantidad", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_glide"), "Glide", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterBool> (pid ("s_mono"), "Mono", false));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("s_level"), "Nivel sinte", NormalisableRange<float> (-24.f, 6.f, 0.1f), 0.f));
    // delay (para todos los sonidos)
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("dly_mix"), "Delay", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("dly_time"), "Delay tiempo", StringArray { "1/16", "1/8", "1/8.", "1/4", "1/4." }, 2));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("dly_fb"), "Delay repeticiones", 0.f, 0.9f, 0.35f));
    ps.push_back (std::make_unique<AudioParameterChoice> (pid ("preset"), "Preset", pr, 0));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("tone"), "Tono", 0.f, 1.f, 0.5f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("attack"), "Ataque", 0.f, 1.f, 0.f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("release"), "Soltar", 0.f, 1.f, 0.5f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("chorus"), "Chorus", 0.f, 1.f, 0.3f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("reverb"), "Reverb", 0.f, 1.f, 0.25f));
    ps.push_back (std::make_unique<AudioParameterFloat> (pid ("volume"), "Volumen",
        NormalisableRange<float> (-36.f, 6.f, 0.1f), -6.f));

    return { ps.begin(), ps.end() };
}

OhRightChordsProcessor::OhRightChordsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "OhRightChords", createLayout())
{
    chordSynth.addSound (new ChordSound());
    for (int i = 0; i < 32; ++i) chordSynth.addVoice (new ChordVoice (shared));
    monoSynth.addSound (new ChordSound());
    monoSynth.addVoice (new ChordVoice (shared));
    bassSynth.addSound (new BassSound());
    for (int i = 0; i < 4; ++i) bassSynth.addVoice (new BassVoice());
    pending.reserve (1024);
    active.reserve (32);
}

bool OhRightChordsProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void OhRightChordsProcessor::prepareToPlay (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    chordSynth.setCurrentPlaybackSampleRate (sampleRate);
    monoSynth.setCurrentPlaybackSampleRate (sampleRate);
    delayBuf.setSize (2, (int) (sampleRate * 3.0) + 1);
    delayBuf.clear(); delayPos = 0;
    delayTime.reset (sampleRate, 0.15);
    bassSynth.setCurrentPlaybackSampleRate (sampleRate);
    chorus.prepare ({ sampleRate, (juce::uint32) maxBlock, 2 });
    chorus.setRate (0.7f); chorus.setDepth (0.35f); chorus.setCentreDelay (9.f); chorus.setFeedback (0.f);
    reverb.setSampleRate (sampleRate);
    bassBuf.setSize (2, maxBlock);
    outGain.reset (sampleRate, 0.05);
    pending.clear(); active.clear(); arpOn = false;
    for (auto& ch : refCount) ch.fill (0);
}

OhRightChordsProcessor::Params OhRightChordsProcessor::readParams() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    Params p;
    for (int i = 0; i < 4; ++i)
        if (v (ID::types[i]) > 0.5f) p.typeMask |= (1 << i);
    p.playStyle = (int) v ("playStyle");
    p.secret = v ("secret") > 0.5f;
    for (int i = 0; i < 4; ++i)
        if (v (ID::exts[i]) > 0.5f) p.ext |= (uint8_t) (1 << i);
    p.keyOn = v ("keyOn") > 0.5f;
    p.keyRoot = (int) v ("keyRoot");
    p.scale = juce::jlimit (0, (int) scales().size() - 1, (int) v ("scale"));
    p.voicing = (int) v ("voicing");
    p.octave = (int) v ("octave");
    p.transpose = (int) v ("transpose");
    p.style = (int) v ("style");
    p.speed = v ("speed");
    p.rate = (int) v ("rate");
    p.pattern = (int) v ("pattern");
    p.bassMode = (int) v ("bassMode");
    p.bassOct = (int) v ("bassOct");
    p.chCh = (int) v ("chCh");
    p.chBass = (int) v ("chBass");
    p.zone = v ("zone") > 0.5f;
    p.sound = v ("sound") > 0.5f;
    p.midiOut = v ("midiOut") > 0.5f;
    return p;
}

double OhRightChordsProcessor::samplesPerStep (const Params& p) const
{
    static const double beats[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return sr * 60.0 / juce::jmax (20.0, bpm) * beats[juce::jlimit (0, 5, p.rate)];
}

void OhRightChordsProcessor::startChord (int note, int vel, juce::int64 t, const Params& p)
{
    int tmask = p.typeMask;
    uint8_t ext = p.ext;
    if (heldZoneMask != 0) tmask = heldZoneMask;
    if (heldZoneExt != 0) ext = heldZoneExt;

    Chord c;
    if (p.keyOn && heldZoneMask == 0)
        c = keyChord (note, p.keyRoot, scales()[(size_t) p.scale], ext);
    else
    {
        c.root = note;
        c.intervals = typeMaskIntervals (tmask, ext, p.secret);
    }

    const int base = c.root + p.transpose + 12 * p.octave;
    std::vector<int> notes;
    for (int i : c.intervals) notes.push_back (base + i);
    applyVoicing (notes, p.voicing);
    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (int n) { return n < 0 || n > 127; }), notes.end());

    ActiveChord ac;
    ac.id = nextId++;
    ac.input = note;
    ac.velocity = vel;

    if (p.bassMode > 0)
    {
        int b = (p.bassMode == 1 ? base : note + p.transpose + 12 * p.octave) - 12 * p.bassOct;
        while (! notes.empty() && b >= notes.front()) b -= 12;
        if (b >= 0 && b <= 127)
        {
            ac.bass = b;
            pending.push_back ({ t, ac.id, true, p.chBass, b, (juce::uint8) vel, false, true });
        }
    }

    dispRoot = ((c.root + p.transpose) % 12 + 12) % 12;
    dispMask = intervalMask (c.intervals);
    dispHeld = true;

    auto ms = [this] (double m) { return (juce::int64) (m * 0.001 * sr); };
    auto push = [&] (juce::int64 when, int n, int v)
    {
        pending.push_back ({ when, ac.id, true, p.chCh, n, (juce::uint8) juce::jlimit (1, 127, v), false, false });
        ac.notes.push_back (n);
    };

    switch (p.style)
    {
        case 1: // Strum
        case 2: // Strum 2 oct
        {
            std::vector<int> seq = notes;
            if (p.style == 2) for (int n : notes) if (n + 12 <= 127) seq.push_back (n + 12);
            sortUnique (seq);
            const double gap = 6.0 + p.speed * 70.0;
            for (size_t i = 0; i < seq.size(); ++i) push (t + ms (gap * (double) i), seq[i], vel);
            break;
        }
        case 3: // Slop
        {
            const double maxMs = 10.0 + p.speed * 90.0;
            for (int n : notes)
                push (t + ms (rng.nextDouble() * maxMs), n, (int) (vel * (0.85f + 0.3f * rng.nextFloat())));
            break;
        }
        case 4: // Arpegio
        case 5: // Arpegio 2 oct
        {
            ac.arpNotes = notes;
            if (p.style == 5) for (int n : notes) if (n + 12 <= 127) ac.arpNotes.push_back (n + 12);
            sortUnique (ac.arpNotes);
            break;
        }
        case 6: // Harp
        {
            std::vector<int> seq;
            for (int o = 0; o < 3; ++o) for (int n : notes) if (n + 12 * o <= 127) seq.push_back (n + 12 * o);
            sortUnique (seq);
            if (seq.size() > 18) seq.resize (18);
            const double gap = 8.0 + (1.0 - p.speed) * 35.0;
            for (size_t i = 0; i < seq.size(); ++i) push (t + ms (gap * (double) i), seq[i], (int) (vel * (1.0 - 0.02 * (double) i)));
            break;
        }
        default:
            for (int n : notes) push (t, n, vel);
            break;
    }

    active.push_back (std::move (ac));
    if (active.size() > 24) stopChord (active.front().input, t, p);

    if (p.style == 4 || p.style == 5)
    {
        arpIdx = 0;
        arpNext = t;
        setArpSource (p, t);
    }
}

void OhRightChordsProcessor::retriggerAll (juce::int64 t, const Params& p)
{
    std::vector<std::pair<int, int>> held;
    for (auto& a : active) held.push_back ({ a.input, a.velocity });
    for (auto& h : held) stopChord (h.first, t, p);
    for (auto& h : held) startChord (h.first, h.second, t, p);
}

void OhRightChordsProcessor::setArpSource (const Params&, juce::int64)
{
    for (auto it = active.rbegin(); it != active.rend(); ++it)
    {
        if (! it->arpNotes.empty())
        {
            if (! arpOn || arpChordId != it->id) { arpChordId = it->id; arpSeq = it->arpNotes; }
            arpOn = true;
            return;
        }
    }
    arpOn = false;
}

void OhRightChordsProcessor::stopChord (int note, juce::int64 t, const Params& p)
{
    auto it = std::find_if (active.rbegin(), active.rend(), [note] (const ActiveChord& a) { return a.input == note; });
    if (it == active.rend()) return;
    ActiveChord ac = *it;
    active.erase (std::next (it).base());

    // sacar las notas que todavía no salieron (strum/arpegio en curso)
    std::array<int, 128> removed {};
    bool bassRemoved = false;
    pending.erase (std::remove_if (pending.begin(), pending.end(), [&] (const Pending& e)
    {
        if (e.chordId != ac.id || ! e.on) return false;
        if (e.isBass) bassRemoved = true;
        else if (! e.isArp) removed[(size_t) e.note]++;
        return true;
    }), pending.end());

    for (int n : ac.notes)
    {
        if (removed[(size_t) n] > 0) { removed[(size_t) n]--; continue; }
        pending.push_back ({ t, ac.id, false, p.chCh, n, 0, false, false });
    }
    if (ac.bass >= 0 && ! bassRemoved)
        pending.push_back ({ t, ac.id, false, p.chBass, ac.bass, 0, false, true });

    if (! ac.arpNotes.empty()) setArpSource (p, t);
    if (active.empty()) dispHeld = false;
}

void OhRightChordsProcessor::stopAll (juce::int64 t)
{
    pending.clear();
    for (int ch = 1; ch <= 16; ++ch)
        for (int n = 0; n < 128; ++n)
            if (refCount[(size_t) ch][(size_t) n] > 0)
            {
                refCount[(size_t) ch][(size_t) n] = 1;
                pending.push_back ({ t, 0, false, ch, n, 0, false, false });
            }
    active.clear();
    arpOn = false;
    dispHeld = false;
}

void OhRightChordsProcessor::advanceArp (juce::int64 until, const Params& p)
{
    if (! arpOn) return;
    const double len = samplesPerStep (p);
    int vel = 100;
    for (auto& a : active) if (a.id == arpChordId) vel = a.velocity;

    while (arpNext < until)
    {
        const int n = (int) arpSeq.size();
        if (n == 0) { arpOn = false; break; }
        int idx = 0;
        switch (p.pattern)
        {
            case 0: idx = arpIdx % n; break;
            case 1: idx = n - 1 - arpIdx % n; break;
            case 2: { const int period = juce::jmax (1, 2 * n - 2); const int k = arpIdx % period; idx = k < n ? k : period - k; break; }
            default: idx = rng.nextInt (n); break;
        }
        ++arpIdx;
        const int note = arpSeq[(size_t) idx];
        pending.push_back ({ arpNext, arpChordId, true, p.chCh, note, (juce::uint8) vel, true, false });
        pending.push_back ({ arpNext + (juce::int64) (len * 0.8), arpChordId, false, p.chCh, note, 0, true, false });
        arpNext += juce::jmax ((juce::int64) 1, (juce::int64) std::llround (len));
    }
}

void OhRightChordsProcessor::dispatch (juce::int64 blockStart, int n, juce::MidiBuffer& out,
                                       juce::MidiBuffer& chordsMidi, juce::MidiBuffer& bassMidi)
{
    const juce::int64 blockEnd = blockStart + n;
    std::stable_sort (pending.begin(), pending.end(), [] (const Pending& a, const Pending& b) { return a.time < b.time; });

    size_t used = 0;
    for (; used < pending.size() && pending[used].time < blockEnd; ++used)
    {
        const auto& e = pending[used];
        const int pos = (int) juce::jlimit<juce::int64> (0, n - 1, e.time - blockStart);
        auto& rc = refCount[(size_t) e.ch][(size_t) e.note];
        auto& target = e.isBass ? bassMidi : chordsMidi;
        if (e.on)
        {
            if (rc > 0)
            {
                auto off = juce::MidiMessage::noteOff (e.ch, e.note);
                out.addEvent (off, pos); target.addEvent (off, pos);
            }
            ++rc;
            auto on = juce::MidiMessage::noteOn (e.ch, e.note, (juce::uint8) e.vel);
            out.addEvent (on, pos); target.addEvent (on, pos);
        }
        else
        {
            if (rc == 0) continue;
            if (--rc == 0)
            {
                auto off = juce::MidiMessage::noteOff (e.ch, e.note);
                out.addEvent (off, pos); target.addEvent (off, pos);
            }
        }
    }
    pending.erase (pending.begin(), pending.begin() + (long) used);
}

void OhRightChordsProcessor::publishSounding()
{
    uint64_t lo = 0, hi = 0;
    for (int ch = 1; ch <= 16; ++ch)
        for (int nn = 0; nn < 128; ++nn)
            if (refCount[(size_t) ch][(size_t) nn] > 0)
            {
                if (nn < 64) lo |= (1ull << nn); else hi |= (1ull << (nn - 64));
            }
    dispNotesLo = lo; dispNotesHi = hi;
}

void OhRightChordsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;

    const Params p = readParams();

    if (lastStyle != p.style)
    {
        if (lastStyle >= 4 && lastStyle <= 5 && ! (p.style >= 4 && p.style <= 5)) arpOn = false;
        lastStyle = p.style;
    }

    juce::MidiBuffer out, chordsMidi, bassMidi;
    const juce::int64 blockStart = sampleCounter;

    if (p.typeMask != lastUiMask || p.ext != lastUiExt)
    {
        lastUiMask = p.typeMask; lastUiExt = p.ext;
        if (p.playStyle >= 1 && heldZoneMask == 0 && ! active.empty()) retriggerAll (blockStart, p);
    }

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const juce::int64 t = blockStart + meta.samplePosition;
        advanceArp (t, p);
        const int note = msg.getNoteNumber();
        const bool inZone = p.zone && note >= kZoneLow && note <= kZoneHigh;

        if (msg.isNoteOn())
        {
            if (inZone)
            {
                const int m = kZoneMap[note - kZoneLow];
                zoneDown[(size_t) (note - kZoneLow)] = true;
                if (m >= 0 && m < 4) heldZoneMask |= (1 << m);
                else if (m >= 10) heldZoneExt |= (uint8_t) (1 << (m - 10));
                if (m >= 0 && p.playStyle >= 1 && ! active.empty()) retriggerAll (t, p);
            }
            else startChord (note, msg.getVelocity(), t, p);
        }
        else if (msg.isNoteOff())
        {
            if (inZone)
            {
                zoneDown[(size_t) (note - kZoneLow)] = false;
                heldZoneMask = 0; heldZoneExt = 0;
                for (int i = 0; i < 13; ++i)
                    if (zoneDown[(size_t) i])
                    {
                        const int m = kZoneMap[i];
                        if (m >= 0 && m < 4) heldZoneMask |= (1 << m);
                        else if (m >= 10) heldZoneExt |= (uint8_t) (1 << (m - 10));
                    }
                if (kZoneMap[note - kZoneLow] >= 0 && p.playStyle == 2 && ! active.empty()) retriggerAll (t, p);
            }
            else stopChord (note, t, p);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            stopAll (t);
        else if (msg.isController() || msg.isPitchWheel() || msg.isChannelPressure())
        {
            auto m2 = msg; m2.setChannel (p.chCh);
            out.addEvent (m2, meta.samplePosition);
            chordsMidi.addEvent (m2, meta.samplePosition);
        }
    }
    advanceArp (blockStart + n, p);
    dispatch (blockStart, n, out, chordsMidi, bassMidi);
    sampleCounter += n;

    zoneType = heldZoneMask;
    zoneExt = heldZoneExt;
    publishSounding();

    // ---- sonido ----
    if (p.sound)
    {
        auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
        shared.preset = juce::jlimit (0, kCustomSound, (int) v ("preset"));
        auto& cp = shared.cp;
        cp.w1 = (int) v ("s_w1"); cp.w2 = (int) v ("s_w2"); cp.o1 = (int) v ("s_o1"); cp.o2 = (int) v ("s_o2");
        cp.semi = (int) v ("s_semi"); cp.fine = v ("s_fine"); cp.mix = v ("s_mix"); cp.sub = v ("s_sub"); cp.noise = v ("s_noise");
        cp.uni = (int) v ("s_uni"); cp.det = v ("s_det"); cp.fm = v ("s_fm");
        cp.ftype = (int) v ("s_ftype"); cp.cut = v ("s_cut"); cp.res = v ("s_res"); cp.drive = v ("s_drive"); cp.fenv = v ("s_fenv");
        cp.aa = v ("s_aa"); cp.ad = v ("s_ad"); cp.as = v ("s_as"); cp.ar = v ("s_ar");
        cp.fa = v ("s_fa"); cp.fd = v ("s_fd"); cp.fs = v ("s_fs"); cp.fr = v ("s_fr");
        cp.lrate = v ("s_lrate"); cp.ltgt = (int) v ("s_ltgt"); cp.ldepth = v ("s_ldepth");
        cp.glide = v ("s_glide"); cp.mono = v ("s_mono") > 0.5f;
        cp.level = juce::Decibels::decibelsToGain (v ("s_level"));
        shared.toneMul = std::pow (2.f, (v ("tone") - 0.5f) * 4.f);
        const float atk = v ("attack");
        shared.attackAdd = atk * atk * 2.f;
        shared.releaseMul = std::pow (2.f, (v ("release") - 0.5f) * 3.f);

        const bool useMono = shared.preset == kCustomSound && shared.cp.mono;
        if (useMono != lastMono) { (lastMono ? monoSynth : chordSynth).allNotesOff (0, true); lastMono = useMono; }
        (useMono ? monoSynth : chordSynth).renderNextBlock (buffer, chordsMidi, 0, n);

        // delay estéreo sincronizado
        const float dmix = v ("dly_mix");
        if (dmix > 0.001f && buffer.getNumChannels() >= 2)
        {
            static const double beats[5] = { 0.25, 0.5, 0.75, 1.0, 1.5 };
            const double secs = juce::jlimit (0.02, 2.9, 60.0 / juce::jmax (20.0, bpm) * beats[juce::jlimit (0, 4, (int) v ("dly_time"))]);
            delayTime.setTargetValue ((float) (secs * sr));
            const float fb = v ("dly_fb");
            const int len = delayBuf.getNumSamples();
            auto* dl = delayBuf.getWritePointer (0); auto* dr = delayBuf.getWritePointer (1);
            auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
            for (int i = 0; i < n; ++i)
            {
                const float dtm = delayTime.getNextValue();
                float rp = (float) delayPos - dtm; while (rp < 0) rp += (float) len;
                const int i0 = (int) rp; const int i1 = (i0 + 1) % len; const float fr = rp - (float) i0;
                const float yl = dl[i0] + (dl[i1] - dl[i0]) * fr;
                const float yr = dr[i0] + (dr[i1] - dr[i0]) * fr;
                // ping-pong
                dl[delayPos] = L[i] + yr * fb;
                dr[delayPos] = R[i] * 0.3f + yl * fb;
                L[i] += yl * dmix; R[i] += yr * dmix;
                if (++delayPos >= len) delayPos = 0;
            }
        }

        if (buffer.getNumChannels() >= 2)
        {
            chorus.setMix (v ("chorus") * 0.6f);
            juce::dsp::AudioBlock<float> block (buffer);
            chorus.process (juce::dsp::ProcessContextReplacing<float> (block));

            juce::Reverb::Parameters rp;
            const float rv = v ("reverb");
            rp.roomSize = 0.82f; rp.damping = 0.45f; rp.width = 1.f;
            rp.wetLevel = rv * 0.45f; rp.dryLevel = 1.f - rv * 0.25f;
            reverb.setParameters (rp);
            reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
        }

        bassBuf.setSize (buffer.getNumChannels(), n, false, false, true);
        bassBuf.clear();
        bassSynth.renderNextBlock (bassBuf, bassMidi, 0, n);
        const float bv = v ("bassVol");
        for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.addFrom (c, 0, bassBuf, c, 0, n, bv);

        outGain.setTargetValue (juce::Decibels::decibelsToGain (v ("volume")));
        outGain.applyGain (buffer, n);
    }
    else
    {
        chordSynth.allNotesOff (0, false);
        monoSynth.allNotesOff (0, false);
        bassSynth.allNotesOff (0, false);
    }

    if (p.midiOut) midi.swapWith (out);
    else midi.clear();
}

void OhRightChordsProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, getNumPrograms() - 1, index);
    currentPatch = index;
    const auto& pt = patches()[(size_t) index];
    auto set = [this] (const char* id, float plain)
    {
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
    };
    set ("preset", (float) pt.sound);
    set ("tone", pt.tone); set ("attack", pt.attack); set ("release", pt.release);
    set ("chorus", pt.chorus); set ("reverb", pt.reverb);
    for (int i = 0; i < 4; ++i) set (ID::types[i], pt.type == i ? 1.f : 0.f);
    for (int i = 0; i < 4; ++i) set (ID::exts[i], ((pt.ext >> i) & 1) ? 1.f : 0.f);
    set ("style", (float) pt.style); set ("speed", pt.speed); set ("rate", (float) pt.rate); set ("pattern", (float) pt.pattern);
    set ("bassMode", (float) pt.bassMode); set ("bassOct", (float) pt.bassOct); set ("bassVol", pt.bassVol);
    set ("voicing", (float) pt.voicing);
    set ("keyOn", 0.f); // cromático
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (rp->getParameterID().startsWith ("s_") || rp->getParameterID().startsWith ("dly_"))
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& kv : juce::StringArray::fromTokens (pt.extra, ";", ""))
        if (kv.containsChar ('='))
        {
            auto id = kv.upToFirstOccurrenceOf ("=", false, false).trim();
            set (id.toRawUTF8(), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        }
    apvts.state.setProperty ("presetName", U (pt.name), nullptr);
}

void OhRightChordsProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void OhRightChordsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* OhRightChordsProcessor::createEditor() { return new OhRightChordsEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OhRightChordsProcessor(); }
