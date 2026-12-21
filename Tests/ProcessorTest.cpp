#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void expect (bool ok, const juce::String& what)
{
    std::printf ("%s %s\n", ok ? "ok   " : "FALLA", what.toRawUTF8());
    if (! ok) ++fails;
}

static void setP (OhRightChordsProcessor& p, const char* id, float plainValue)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plainValue));
}

struct Run
{
    OhRightChordsProcessor& p;
    juce::AudioBuffer<float> buf { 2, 512 };
    std::vector<juce::MidiMessage> outs; // con timestamp absoluto en samples
    juce::int64 t = 0;
    float peak = 0; bool finite = true;

    void block (juce::MidiBuffer in = {})
    {
        p.processBlock (buf, in);
        for (const auto m : in)
        {
            auto msg = m.getMessage();
            msg.setTimeStamp ((double) (t + m.samplePosition));
            outs.push_back (msg);
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) finite = false;
                peak = juce::jmax (peak, std::abs (v));
            }
        t += 512;
    }
    void on (int n, int pos = 0, int ch = 1)  { juce::MidiBuffer b; b.addEvent (juce::MidiMessage::noteOn (ch, n, (juce::uint8) 100), pos); block (b); }
    void off (int n, int pos = 0, int ch = 1) { juce::MidiBuffer b; b.addEvent (juce::MidiMessage::noteOff (ch, n), pos); block (b); }
    std::vector<int> onNotes (int ch = 1) const
    {
        std::vector<int> v;
        for (auto& m : outs) if (m.isNoteOn() && m.getChannel() == ch) v.push_back (m.getNoteNumber());
        return v;
    }
    int onCount() const { int c = 0; for (auto& m : outs) if (m.isNoteOn()) ++c; return c; }
    int offCount() const { int c = 0; for (auto& m : outs) if (m.isNoteOff()) ++c; return c; }
};

static juce::String str (const std::vector<int>& v)
{
    juce::StringArray s; for (int i : v) s.add (juce::String (i)); return s.joinIntoString (",");
}

// mide nivel y espectro de cada preset (para nivelar la librería)
static void measurePresets()
{
    OhRightChordsProcessor p;
    p.prepareToPlay (48000.0, 512);
    auto dir = juce::File::getCurrentWorkingDirectory().getChildFile ("presets_wav");
    dir.createDirectory();
    for (int i = 0; i < p.getNumPrograms(); ++i)
    {
        p.setCurrentProgram (i);
        setP (p, "style", 0.f); setP (p, "keyOn", 0.f); setP (p, "latch", 0.f); setP (p, "bassMode", 0.f);
        const bool mono = p.apvts.getRawParameterValue ("s_mono")->load() > 0.5f && (int) p.apvts.getRawParameterValue ("preset")->load() == ohr::kCustomSound;
        struct Ev { int t; bool on; int n; };
        std::vector<Ev> evs;
        const int S = 48000;
        if (mono) { int notes[6] = { 60, 63, 67, 70, 67, 65 }; for (int k = 0; k < 6; ++k) { evs.push_back ({ k * S / 2, true, notes[k] }); evs.push_back ({ k * S / 2 + S / 2 - 400, false, notes[k] }); } }
        else { for (int n : { 57, 60, 64, 67 }) { evs.push_back ({ 0, true, n }); evs.push_back ({ 3 * S, false, n }); } }
        const int total = 5 * S;
        juce::AudioBuffer<float> all (2, total); all.clear();
        juce::AudioBuffer<float> buf (2, 512);
        { juce::MidiBuffer none; for (int k = 0; k < 6 * S / 512; ++k) p.processBlock (buf, none); } // que se apague lo anterior
        for (int t = 0; t < total; t += 512)
        {
            juce::MidiBuffer mb;
            for (auto& e : evs) if (e.t >= t && e.t < t + 512)
                mb.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.n, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, e.n), e.t - t);
            p.processBlock (buf, mb);
            const int n = std::min (512, total - t);
            for (int ch = 0; ch < 2; ++ch) all.copyFrom (ch, t, buf, ch, 0, n);
        }
        // RMS de la parte sonando (0..3 s), pico, y cuánto queda al final (notas colgadas)
        double sum = 0; float peak = 0; bool bad = false; double hi = 0, tot = 0; float prevL = 0;
        for (int k = 0; k < 3 * S; ++k)
            for (int ch = 0; ch < 2; ++ch)
            {
                const float x = all.getSample (ch, k);
                if (! std::isfinite (x)) bad = true;
                sum += x * x; peak = std::max (peak, std::abs (x));
                if (ch == 0) { const float d = x - prevL; prevL = x; hi += d * d; tot += x * x; }
            }
        const double rms = std::sqrt (sum / (2.0 * 3 * S));
        const float tail = all.getMagnitude (total - 4800, 4800);
        std::printf ("LVL\t%s\t%.1f\t%.1f\t%.2f\t%.4f\t%d\n", ohr::patches()[(size_t) i].name, juce::Decibels::gainToDecibels ((float) rms, -120.f),
                     juce::Decibels::gainToDecibels (peak, -120.f), tot > 0 ? std::sqrt (hi / tot) : 0.0, tail, bad ? 1 : 0);
        auto f = dir.getChildFile (juce::String (i).paddedLeft ('0', 3) + ".wav");
        f.deleteFile();
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (f), 48000.0, 2, 16, {}, 0)))
            w->writeFromAudioSampleBuffer (all, 0, total);
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    if (std::getenv ("OHR_LEVELS") != nullptr) { measurePresets(); return 0; }
    {
        OhRightChordsProcessor p;
        p.prepareToPlay (48000.0, 512);
        // registro fijo (como el Orchid): C en cualquier octava suena en el mismo lugar
        {
            setP (p, "hold2", 1.f);
            Run a { p }; a.block(); a.on (60); a.block(); const auto lowC = str (a.onNotes()); a.off (60); a.block();
            Run b { p }; b.on (84); b.block(); const auto highC = str (b.onNotes()); b.off (84); b.block();
            Run c2 { p }; c2.on (71); c2.block(); const auto bMaj = str (c2.onNotes()); c2.off (71); c2.block();
            expect (lowC == highC, "registro fijo: C3 y C5 suenan igual: " + lowC + " / " + highC);
            std::printf ("  C = %s   B = %s\n", lowC.toRawUTF8(), bMaj.toRawUTF8());
            setP (p, "hold2", 0.f);
        }
        setP (p, "fixreg", 0.f); // el resto de las pruebas usa la octava de la tecla

        { Run r { p }; r.on (60); r.block(); r.off (60);
          expect (str (r.onNotes()) == "60", "sin botones suena la nota sola: " + str (r.onNotes())); }
        // mapear el botón "min" a un CC del controlador y tocar con él
        {
            p.learnTarget = 1;
            { Run r { p }; juce::MidiBuffer b; b.addEvent (juce::MidiMessage::controllerEvent (1, 20, 127), 0); r.block (b); }
            expect (p.ccMap[1].load() == 20, "min aprendido en CC 20");
            Run r { p };
            { juce::MidiBuffer b; b.addEvent (juce::MidiMessage::controllerEvent (1, 20, 127), 0); r.block (b); }
            r.on (60); r.block();
            expect (str (r.onNotes()) == "60,63,67", "CC 20 apretado + C = Cm: " + str (r.onNotes()));
            r.off (60);
            { juce::MidiBuffer b; b.addEvent (juce::MidiMessage::controllerEvent (1, 20, 0), 0); r.block (b); }
            Run r3 { p }; r3.on (62); r3.block();
            expect (str (r3.onNotes()) == "62", "CC 20 suelto = nota sola: " + str (r3.onNotes()));
            r3.off (62);
            // y con el parámetro de Ableton (MIDI Map)
            setP (p, "hold2", 1.f);
            Run r2 { p }; r2.block(); r2.on (60); r2.block();
            expect (str (r2.onNotes()) == "60,64,67", "parametro Mantener maj + C = C: " + str (r2.onNotes()));
            r2.off (60); setP (p, "hold2", 0.f); r2.block();
            p.ccMap[1] = -1; p.noteMap[1] = 38;
        }
        setP (p, "latch", 1.f); // el resto de las pruebas usa la memoria (tipos del preset)

        { Run r { p }; r.on (60); r.block(); r.off (60);
          expect (str (r.onNotes()) == "60,64,67", "C mayor por defecto: " + str (r.onNotes()));
          expect (r.offCount() == 3, "se apagan las 3 notas");
          expect (r.peak > 0.01f && r.finite, "suena el sinte interno (pico " + juce::String (r.peak, 3) + ")"); }

        setP (p, "extM7", 1.f);
        { Run r { p }; r.on (62); r.off (62);
          expect (str (r.onNotes()) == "62,66,69,73", "Dmaj7: " + str (r.onNotes())); }
        setP (p, "extM7", 0.f);

        { Run r { p }; // zona de control: MIN (D1=38) + m7 (A1=45), después A2=57
          r.on (38); r.on (45); r.on (57);
          expect (str (r.onNotes()) == "57,60,64,67", "Zona MIN + m7 -> Am7: " + str (r.onNotes()));
          expect (p.zoneType.load() == (1 << ohr::kMin), "display ve la zona apretada");
          r.off (57); r.off (45); r.off (38);
          expect (r.offCount() == 4, "se apagan las notas del Am7"); }

        { Run r { p }; // acorde secreto: DIM (C1) + MAJ (E1) -> aumentado
          r.on (36); r.on (40); r.on (60); r.off (60); r.off (40); r.off (36);
          expect (str (r.onNotes()) == "60,64,68", "Secreto DIM+MAJ = Caug: " + str (r.onNotes())); }

        setP (p, "maj", 0.f); setP (p, "playStyle", 1.f);
        { Run r { p }; // Avanzado: nota sola, despues apreto MIN + m7 y salta el acorde
          r.on (57); r.on (38); r.on (45); r.off (45); r.off (38);
          auto on = r.onNotes();
          expect (str (on).startsWith ("57,") && str (on).endsWith ("57,60,64,67"), "Avanzado: A sola y despues Am7: " + str (on));
          const int offsBefore = r.offCount();
          r.off (57);
          expect (r.offCount() > offsBefore, "Avanzado: al soltar la nota se apaga"); }
        setP (p, "playStyle", 2.f);
        { Run r { p }; // Libre: al soltar el tipo vuelve a la nota sola
          r.on (57); r.on (38); r.off (38);
          auto on = r.onNotes();
          expect (str (on).endsWith ("57,60,64,57"), "Libre: A -> Am -> A sola: " + str (on));
          r.off (57); }
        setP (p, "playStyle", 0.f); setP (p, "maj", 1.f);

        setP (p, "keyOn", 1.f); setP (p, "keyRoot", 0.f); setP (p, "scale", 0.f);
        { Run r { p }; r.on (64); r.off (64); r.on (71); r.off (71);
          expect (str (r.onNotes()) == "64,67,71,71,74,77", "Tonalidad C mayor: E -> Em, B -> Bdim: " + str (r.onNotes())); }
        setP (p, "keyOn", 0.f);

        setP (p, "bassMode", 1.f);
        { Run r { p }; r.on (60); r.off (60);
          auto b = r.onNotes (3);
          expect (b.size() == 1 && b[0] == 48, "Bajo en canal 3 una octava abajo: " + str (b)); }
        setP (p, "bassMode", 0.f);

        setP (p, "style", 1.f); setP (p, "speed", 0.5f);
        { Run r { p }; r.on (60); for (int i = 0; i < 8; ++i) r.block();
          std::vector<double> ts; for (auto& m : r.outs) if (m.isNoteOn()) ts.push_back (m.getTimeStamp());
          expect (ts.size() == 3 && ts[1] > ts[0] && ts[2] > ts[1], "Strum escalona las notas (" + juce::String (ts.size() ? ts.back() - ts.front() : 0) + " samples)");
          r.off (60); }

        setP (p, "style", 4.f); setP (p, "rate", 3.f);
        { Run r { p }; r.on (60); for (int i = 0; i < 100; ++i) r.block(); // ~1 s a 120 bpm, 1/16 = 6000 samples
          const int n = r.onCount();
          expect (n >= 7 && n <= 10, "Arpegio 1/16 a 120 bpm toca ~8 notas por segundo: " + juce::String (n));
          r.off (60); for (int i = 0; i < 20; ++i) r.block();
          expect (r.onCount() == n && r.onCount() == r.offCount(), "Arpegio frena al soltar y no quedan notas colgadas"); }

        setP (p, "style", 6.f);
        { Run r { p }; r.on (60); for (int i = 0; i < 60; ++i) r.block(); r.off (60); r.block();
          expect (r.onCount() == 9 && r.offCount() == 9, "Harp recorre 3 octavas: " + juce::String (r.onCount())); }
        setP (p, "style", 0.f);

        setP (p, "midiOut", 0.f);
        { Run r { p }; r.on (60); r.off (60); expect (r.outs.empty(), "MIDI OUT apagado no manda nada"); }
        setP (p, "midiOut", 1.f);

        // todos los presets suenan y no cuelgan notas
        for (int i = 0; i < p.getNumPrograms(); ++i)
        {
            p.setCurrentProgram (i);
            Run r { p }; r.on (57); for (int k = 0; k < 60; ++k) r.block(); r.off (57); for (int k = 0; k < 400; ++k) r.block();
            expect (r.peak > 0.01f && r.peak < 1.5f && r.finite && r.onCount() == r.offCount(),
                    "Preset " + p.getProgramName (i) + ": pico " + juce::String (r.peak, 2) + ", notas " + juce::String (r.onCount()));
        }
        // muestra de audio de cada preset: Am - F - C - Em
        {
            juce::AudioBuffer<float> all (2, 0);
            const double sr = 48000.0;
            p.prepareToPlay (sr, 512);
            for (int i = 0; i < p.getNumPrograms(); ++i)
            {
                p.setCurrentProgram (i);
                const int baseExt = (int) ohr::patches()[(size_t) i].ext;
                const bool lead = ohr::patches()[(size_t) i].type < 0;
                struct Step { int root; int type; };
                const Step prog[4] = { { 57, 1 }, { 53, 2 }, { 60, 2 }, { 52, 1 } };
                const int stepLen = (int) (sr * 2.0 / 512.0); // 2 segundos por acorde
                juce::AudioBuffer<float> out (2, (stepLen * 4 + 150) * 512);
                int w = 0;
                juce::AudioBuffer<float> b (2, 512);
                if (lead)
                {
                    // melodía en La menor: (nota, duración en bloques)
                    const int mel[][2] = { { 69, 30 }, { 72, 22 }, { 76, 40 }, { 74, 22 }, { 72, 22 }, { 71, 30 }, { 69, 22 }, { 67, 22 }, { 69, 120 } };
                    for (auto& nd : mel)
                        for (int blk = 0; blk < nd[1]; ++blk)
                        {
                            juce::MidiBuffer m;
                            if (blk == 0) m.addEvent (juce::MidiMessage::noteOn (1, nd[0], (juce::uint8) 100), 0);
                            if (blk == nd[1] - 2) m.addEvent (juce::MidiMessage::noteOff (1, nd[0]), 0);
                            p.processBlock (b, m);
                            for (int c = 0; c < 2; ++c) out.copyFrom (c, w, b, c, 0, 512);
                            w += 512;
                        }
                }
                for (int s = 0; s < (lead ? 0 : 4); ++s)
                {
                    int ext = baseExt;
                    if (prog[s].type == 2 && (ext & 2)) ext = (ext & ~2) | 4; // en mayores: m7 -> M7
                    if (prog[s].type == 1 && (ext & 4)) ext = (ext & ~4) | 2; // en menores: M7 -> m7
                    for (int k = 0; k < 4; ++k) setP (p, ID::types[k], k == prog[s].type ? 1.f : 0.f);
                    for (int k = 0; k < 4; ++k) setP (p, ID::exts[k], ((ext >> k) & 1) ? 1.f : 0.f);
                    for (int blk = 0; blk < stepLen; ++blk)
                    {
                        juce::MidiBuffer m;
                        if (blk == 0) m.addEvent (juce::MidiMessage::noteOn (1, prog[s].root, (juce::uint8) 96), 0);
                        if (blk == stepLen - 3) m.addEvent (juce::MidiMessage::noteOff (1, prog[s].root), 0);
                        p.processBlock (b, m);
                        for (int c = 0; c < 2; ++c) out.copyFrom (c, w, b, c, 0, 512);
                        w += 512;
                    }
                }
                for (int blk = 0; blk < 150; ++blk)
                {
                    juce::MidiBuffer m; p.processBlock (b, m);
                    for (int c = 0; c < 2; ++c) out.copyFrom (c, w, b, c, 0, 512);
                    w += 512;
                }
                const int start = all.getNumSamples();
                all.setSize (2, start + w, true, true);
                for (int c = 0; c < 2; ++c) all.copyFrom (c, start, out, c, 0, w);
                juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile ("demo_" + juce::String (i) + ".wav"));
                f.deleteFile();
                if (auto* fos = new juce::FileOutputStream (f))
                    if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (juce::WavAudioFormat().createWriterFor (fos, sr, 2, 24, {}, 0)))
                        writer->writeFromAudioSampleBuffer (out, 0, w);
            }
            p.prepareToPlay (48000.0, 512);
        }

        // captura de la interfaz con el preset Nitro Dream
        p.setCurrentProgram (1);
        { Run r { p }; r.on (57); for (int k = 0; k < 10; ++k) r.block(); r.off (57); for (int k = 0; k < 10; ++k) r.block(); }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setBounds (0, 0, ed->getWidth(), ed->getHeight());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.f);
        auto shot = [&] (const char* name)
        {
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.f);
            juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (name));
            out.deleteFile();
            juce::FileOutputStream fos (out);
            juce::PNGImageFormat().writeImageToStream (im, fos);
        };
        juce::ignoreUnused (img);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        shot ("ui_vacio.png");
        // tocar una progresión grabando: Am9  Fmaj7  Dm9  E7  y quedarse en Am9
        {
            p.recArmed = true;
            Run r { p };
            struct Ch { int note, mask, ext; } prog[5] = { { 57, 1 << ohr::kMin, 1 << ohr::kExt9 }, { 53, 1 << ohr::kMaj, 1 << ohr::kExtM7 },
                                                           { 50, 1 << ohr::kMin, 1 << ohr::kExt9 }, { 52, 1 << ohr::kMaj, 1 << ohr::kExtm7 },
                                                           { 57, 1 << ohr::kMin, 1 << ohr::kExt9 } };
            const int perBar = (int) (48000.0 * 2.0 / 512.0); // 1 compás a 120
            for (int i = 0; i < 5; ++i)
            {
                p.uiHeldMask = prog[i].mask; p.uiHeldExt = prog[i].ext;
                r.block(); r.on (prog[i].note);
                for (int k = 0; k < perBar - 2; ++k) r.block();
                juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
                if (i < 4) { r.off (prog[i].note); r.block(); }
            }
            p.recArmed = false;
            juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
            if (auto* oe = dynamic_cast<OhRightChordsEditor*> (ed.get())) oe->selectFirstSuggestion();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
            shot ("ui.png");
            if (auto* oe = dynamic_cast<OhRightChordsEditor*> (ed.get())) oe->testRoll (2, 8);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
            shot ("ui_dado.png");
            if (auto* oe = dynamic_cast<OhRightChordsEditor*> (ed.get())) { oe->showPage (3); juce::MessageManager::getInstance()->runDispatchLoopUntil (300); shot ("ui_simple.png"); oe->showPage (0); }
            { const juce::ScopedLock sl (p.takeLock); for (auto& c : p.take) std::printf ("  toma %.2f +%.2f %s (%d)\n", c.start, c.len, c.name.toRawUTF8(), (int) c.notes.size()); expect (p.take.size() >= 4, "la toma grabo los acordes: " + juce::String ((int) p.take.size())); }
            // soltar un .mid de 2 acordes en la toma (como si lo arrastraras)
            {
                const size_t before = p.take.size();
                juce::MidiMessageSequence seq;
                for (int n : { 60, 64, 67 }) { seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 0.0); seq.addEvent (juce::MidiMessage::noteOff (1, n), 1919.0); }
                for (int n : { 57, 60, 64 }) { seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 1920.0); seq.addEvent (juce::MidiMessage::noteOff (1, n), 3839.0); }
                seq.updateMatchedPairs();
                juce::MidiFile mf; mf.setTicksPerQuarterNote (960); mf.addTrack (seq);
                auto f = juce::File::getCurrentWorkingDirectory().getChildFile ("prueba.mid");
                f.deleteFile(); { juce::FileOutputStream o (f); mf.writeTo (o); }
                p.takeClear();
                if (auto* oe = dynamic_cast<OhRightChordsEditor*> (ed.get())) oe->testDrop (f.getFullPathName(), 10);
                const juce::ScopedLock sl (p.takeLock);
                for (auto& c : p.take) std::printf ("  soltado %.2f +%.2f %s (%d)\n", c.start, c.len, c.name.toRawUTF8(), (int) c.notes.size());
                expect (p.take.size() == 2 && p.take[1].start == 2.0, "soltar un .mid en la toma: " + juce::String ((int) p.take.size()));
                juce::ignoreUnused (before);
            }
            r.off (57); r.block();
            p.uiHeldMask = 0; p.uiHeldExt = 0; r.block();
        }
        p.setCurrentProgram (9);
        if (auto* oe = dynamic_cast<OhRightChordsEditor*> (ed.get())) { oe->showPage (1); juce::MessageManager::getInstance()->runDispatchLoopUntil (200); shot ("ui_ajustes.png");
            oe->showPage (2); juce::MessageManager::getInstance()->runDispatchLoopUntil (200); shot ("ui_sinte.png"); oe->showPage (0); }
        std::printf ("capturas listas\n");
        // muestra de audio: una tirada de dado por mood
        {
            ed.reset();
            const int sounds[6] = { 2, 4, 1, 8, 7, 2 };
            const double spb = 48000.0 * 60.0 / 100.0; // 100 bpm
            juce::AudioBuffer<float> all (2, (int) (48000.0 * 6 * 11.0));
            all.clear();
            int writePos = 0;
            ohr::Inspirer insp (11);
            for (int m = 0; m < 6; ++m)
            {
                p.setCurrentProgram (sounds[m]);
                setP (p, "style", 0.f); setP (p, "keyOn", 0.f); setP (p, "latch", 0.f); setP (p, "bassMode", 0.f);
                p.uiHeldMask = 0; p.uiHeldExt = 0;
                auto prog = insp.roll (m, 4, ohr::KeyGuess { 9, true }, {});
                std::printf ("  %s:", ohr::moods()[(size_t) m].name); for (auto& c : prog) std::printf (" %s", c.name.c_str()); std::printf ("\n");
                struct Ev { juce::int64 t; bool on; int n; };
                std::vector<Ev> evs;
                for (auto& c : prog) for (int n : c.notes) { evs.push_back ({ (juce::int64) (c.start * spb), true, n }); evs.push_back ({ (juce::int64) ((c.start + c.len) * spb) - 200, false, n }); }
                const juce::int64 total = (juce::int64) (16 * spb + 48000 * 1.4);
                juce::AudioBuffer<float> buf (2, 512);
                for (juce::int64 t = 0; t < total; t += 512)
                {
                    juce::MidiBuffer mb;
                    for (auto& e : evs) if (e.t >= t && e.t < t + 512)
                        mb.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.n, (juce::uint8) 92) : juce::MidiMessage::noteOff (1, e.n), (int) (e.t - t));
                    p.processBlock (buf, mb);
                    const int n = std::min (512, all.getNumSamples() - writePos);
                    if (n <= 0) break;
                    for (int ch = 0; ch < 2; ++ch) all.copyFrom (ch, writePos, buf, ch, 0, n);
                    writePos += n;
                }
            }
            juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile ("dado_moods.wav"));
            f.deleteFile();
            all.applyGain (0.9f / juce::jmax (0.01f, all.getMagnitude (0, writePos)));
            if (auto* fos = new juce::FileOutputStream (f))
                if (auto w = std::unique_ptr<juce::AudioFormatWriter> (juce::WavAudioFormat().createWriterFor (fos, 48000.0, 2, 24, {}, 0)))
                    w->writeFromAudioSampleBuffer (all, 0, writePos);
        }
        ed.reset();
        p.releaseResources();
    }
    std::printf (fails ? "%d FALLAS\n" : "TODO OK\n", fails);
    return fails;
}
