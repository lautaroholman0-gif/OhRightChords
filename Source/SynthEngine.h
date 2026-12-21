// OhRightChords - sinte interno (acordes + bajo)
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

namespace ohr
{
constexpr float kTwoPi = 6.283185307179586f;

struct PresetDef
{
    const char* name;
    int engine;               // 0 FM piano, 1 pad, 2 pluck, 3 órgano, 4 lo-fi, 5 campana
    float a, d, s, r;         // envolvente de volumen
    float cutoff, fenvAmt;    // filtro (Hz) y cuánto lo abre la envolvente (Hz)
    float fa, fd, fs, fr;     // envolvente del filtro
    float q;
    float gain;
    float detune = 10.f;      // cents (pads)
    float wow = 0.f;          // cuánto se mueve la afinación (cinta)
};

inline const std::array<PresetDef, 10>& presets()
{
    static const std::array<PresetDef, 10> p { {
        { "Rhodes",          0, 0.002f, 4.0f, 0.0f, 0.35f, 7000.f,    0.f, 0.001f, 1.f, 1.f, 0.3f, 0.7f, 0.5f },
        { "Pad",             1, 0.45f,  1.2f, 0.8f, 1.40f, 1200.f, 2200.f, 0.80f,  2.f, 0.4f, 1.5f, 0.9f, 1.4f },
        { "Pluck",           2, 0.001f, 0.6f, 0.0f, 0.30f,  350.f, 5200.f, 0.001f, 0.28f, 0.f, 0.3f, 1.4f, 1.2f },
        { "\xc3\x93rgano",   3, 0.006f, 0.1f, 1.0f, 0.10f, 6000.f,    0.f, 0.001f, 1.f, 1.f, 0.1f, 0.7f, 1.25f },
        { "Lo-Fi Keys",      4, 0.004f, 1.8f, 0.25f, 0.5f, 1700.f,  600.f, 0.001f, 0.6f, 0.f, 0.5f, 0.8f, 1.0f, 10.f, 0.0045f },
        { "Campana",         5, 0.001f, 3.0f, 0.0f, 1.00f, 9000.f,    0.f, 0.001f, 1.f, 1.f, 1.0f, 0.7f, 0.47f },
        { "Dream Pad",       1, 0.90f,  2.0f, 0.85f, 2.2f,  900.f, 1500.f, 1.2f,  3.0f, 0.5f, 2.0f, 0.9f, 1.8f, 14.f, 0.003f },
        { "Tape Keys",       0, 0.003f, 3.5f, 0.0f, 0.40f, 3200.f,    0.f, 0.001f, 1.f, 1.f, 0.3f, 0.7f, 1.05f, 10.f, 0.006f },
        { "Glass Pluck",     2, 0.001f, 1.1f, 0.0f, 0.50f,  900.f, 7000.f, 0.001f, 0.45f, 0.f, 0.4f, 1.6f, 1.15f, 10.f, 0.0015f },
        { "Juno Strings",    1, 0.35f,  1.0f, 0.9f, 1.10f, 2600.f,  800.f, 0.4f,  1.5f, 0.6f, 1.0f, 0.7f, 1.35f, 8.f, 0.002f },
    } };
    return p;
}

constexpr int kCustomSound = 10; // índice de "Mi sinte" en la lista de sonidos

// Parámetros del sinte propio
struct CustomParams
{
    int w1 = 0, w2 = 0, o1 = 0, o2 = 0, semi = 0; float fine = 0;
    float mix = 0.3f, sub = 0, noise = 0; int uni = 3; float det = 0.25f, fm = 0;
    int ftype = 0; float cut = 2500, res = 0.2f, drive = 0.1f, fenv = 0.3f;
    float aa = 0.005f, ad = 0.6f, as = 0.8f, ar = 0.3f, fa = 0.005f, fd = 0.5f, fs = 0.3f, fr = 0.4f;
    float lrate = 5, ldepth = 0; int ltgt = 0;
    float glide = 0; bool mono = false; float level = 1;
    float wow = 0, crush = 0, penv = 0, pdec = 0.08f, kdec = 0.6f;
};

// Parámetros compartidos (los escribe el hilo de audio al principio de cada bloque)
struct SynthShared
{
    CustomParams cp;
    float lastFreq = 0; // para el glide
    int preset = 0;
    float toneMul = 1.f;     // multiplica el corte del filtro
    float attackAdd = 0.f;   // segundos extra de ataque
    float releaseMul = 1.f;
};

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}

struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 1, a2 = 0, a3 = 0;
    void set (float fc, float q, float sr)
    {
        fc = juce::jlimit (20.f, sr * 0.45f, fc);
        const float g = std::tan (juce::MathConstants<float>::pi * fc / sr);
        k = 1.f / q;
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float k = 1.f;
    float process (float v0, int type) // 0 LP 1 HP 2 BP
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
        if (type == 1) return v0 - k * v1 - v2;
        if (type == 2) return v1 * k;
        return v2;
    }
    float lp (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
        return v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

struct ChordSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class ChordVoice : public juce::SynthesiserVoice
{
public:
    explicit ChordVoice (const SynthShared& s) : shared (s) {}

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<ChordSound*> (s) != nullptr; }

    void startNote (int note, float vel, juce::SynthesiserSound*, int) override
    {
        custom = shared.preset == kCustomSound;
        if (custom) { startCustom (note, vel); return; }
        const auto& p = presets()[(size_t) shared.preset];
        def = &p;
        freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        velocity = vel;
        pan = juce::jlimit (0.15f, 0.85f, 0.5f + (note - 60) * 0.012f);
        for (auto& ph : phases) ph = rng.nextFloat();
        modPhase = 0; time = 0; lfo = rng.nextFloat();
        filter.reset();

        const float sr = (float) getSampleRate();
        juce::ADSR::Parameters ap { p.a + shared.attackAdd, p.d, p.s, p.r * shared.releaseMul };
        amp.setSampleRate (sr); amp.setParameters (ap); amp.noteOn();
        juce::ADSR::Parameters fp { p.fa + shared.attackAdd * 0.5f, p.fd, p.fs, p.fr * shared.releaseMul };
        fenv.setSampleRate (sr); fenv.setParameters (fp); fenv.noteOn();
        counter = 0;
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) { amp.noteOff(); fenv.noteOff(); }
        else { amp.reset(); clearCurrentNote(); }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (custom) { renderCustom (out, start, num); return; }
        if (! isVoiceActive() || def == nullptr) return;
        const float sr = (float) getSampleRate();
        const auto& p = *def;
        const float dt = freq / sr;
        auto* L = out.getWritePointer (0);
        auto* R = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;
        const float g = p.gain * (0.35f + 0.65f * velocity) * 0.16f;
        const float gl = g * std::sqrt (1.f - pan), gr = g * std::sqrt (pan);

        for (int i = start; i < start + num; ++i)
        {
            if ((counter++ & 15) == 0)
            {
                const float fe = fenv.getNextSample();
                filter.set ((p.cutoff + p.fenvAmt * fe * (0.5f + 0.5f * velocity)) * shared.toneMul, p.q, sr);
            }
            float x = 0.f;
            const float t = time;
            lfo += 0.55f / sr; if (lfo >= 1.f) lfo -= 1.f;
            const float wowMul = 1.f + p.wow * std::sin (kTwoPi * lfo);
            switch (p.engine)
            {
                case 0: // piano eléctrico FM
                {
                    const float idx = (1.6f * std::exp (-t * 1.6f) + 0.25f) * (0.4f + velocity);
                    const float mod = std::sin (kTwoPi * modPhase);
                    x = std::sin (kTwoPi * phases[0] + idx * mod);
                    x += 0.18f * velocity * std::exp (-t * 18.f) * std::sin (kTwoPi * phases[1] * 14.f);
                    modPhase += dt; if (modPhase >= 1.f) modPhase -= 1.f;
                    break;
                }
                case 1: // pad de sierras desafinadas
                {
                    const float dr = std::pow (2.f, p.detune / 1200.f);
                    const float det[3] = { 1.f / dr, 1.f, dr };
                    for (int k = 0; k < 3; ++k)
                    {
                        const float d = dt * det[k] * wowMul;
                        x += (2.f * phases[(size_t) k] - 1.f - polyBlep (phases[(size_t) k], d)) * 0.33f;
                        phases[(size_t) k] += d; if (phases[(size_t) k] >= 1.f) phases[(size_t) k] -= 1.f;
                    }
                    x += 0.3f * std::sin (kTwoPi * phases[3]);
                    phases[3] += dt * 0.5f; if (phases[3] >= 1.f) phases[3] -= 1.f;
                    break;
                }
                case 2: // pluck sierra + cuadrada
                {
                    const float s1 = 2.f * phases[0] - 1.f - polyBlep (phases[0], dt);
                    const float d2 = dt * 1.004f;
                    float ph2 = phases[1];
                    float sq = (ph2 < 0.5f ? 1.f : -1.f) + polyBlep (ph2, d2) - polyBlep (std::fmod (ph2 + 0.5f, 1.f), d2);
                    x = 0.6f * s1 + 0.4f * sq;
                    phases[1] += d2; if (phases[1] >= 1.f) phases[1] -= 1.f;
                    break;
                }
                case 3: // órgano (drawbars)
                {
                    const float h[5] = { 1.f, 2.f, 3.f, 4.f, 6.f };
                    const float w[5] = { 0.6f, 0.45f, 0.3f, 0.2f, 0.12f };
                    for (int k = 0; k < 5; ++k) x += w[k] * std::sin (kTwoPi * std::fmod (phases[0] * h[k], 1.f));
                    x *= 0.8f;
                    break;
                }
                case 4: // lo-fi keys con wow
                {
                    const float tri = 1.f - 4.f * std::abs (phases[0] - 0.5f);
                    x = 0.55f * tri + 0.5f * std::sin (kTwoPi * phases[0]);
                    break;
                }
                default: // campana FM
                {
                    const float idx = 3.f * std::exp (-t * 2.2f) * (0.3f + velocity);
                    x = std::sin (kTwoPi * phases[0] + idx * std::sin (kTwoPi * modPhase));
                    modPhase += dt * 3.5f; if (modPhase >= 1.f) modPhase -= 1.f;
                    break;
                }
            }

            if (p.engine != 1)
            {
                const float step = dt * wowMul;
                phases[0] += step; if (phases[0] >= 1.f) phases[0] -= 1.f;
                if (p.engine == 0) { phases[1] += dt; if (phases[1] >= 1.f) phases[1] -= 1.f; }
            }

            x = filter.lp (x) * amp.getNextSample();
            L[i] += x * gl;
            if (R) R[i] += x * gr;
            time += 1.f / sr;

            if (! amp.isActive()) { clearCurrentNote(); break; }
        }
    }

private:
    static float wave (int type, float ph, float dt)
    {
        switch (type)
        {
            case 0: return 2.f * ph - 1.f - polyBlep (ph, dt);
            case 1: return (ph < 0.5f ? 1.f : -1.f) + polyBlep (ph, dt) - polyBlep (std::fmod (ph + 0.5f, 1.f), dt);
            case 2: return std::sin (kTwoPi * ph);
            case 3: return 1.f - 4.f * std::abs (ph - 0.5f);
            default: return (ph < 0.25f ? 1.f : -1.f) + polyBlep (ph, dt) - polyBlep (std::fmod (ph + 0.75f, 1.f), dt);
        }
    }

    void startCustom (int note, float vel)
    {
        const auto& c = shared.cp;
        velocity = vel;
        targetFreq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        auto& sh = const_cast<SynthShared&> (shared);
        curFreq = (c.glide > 0.001f && sh.lastFreq > 0.f) ? sh.lastFreq : targetFreq;
        sh.lastFreq = targetFreq;
        for (auto& ph : u1) ph = rng.nextFloat();
        for (auto& ph : u2) ph = rng.nextFloat();
        if (c.fm > 0.001f) u2 = u1; // FM: portadora y moduladora en fase, así cada nota suena igual
        subPh = 0; lfo = 0; counter = 0; age = 0; holdCount = 0; holdL = holdR = 0;
        fL.reset(); fR.reset();
        wowPh = rng.nextFloat(); wowRate = 0.45f + rng.nextFloat() * 0.6f; flut = 0; flutTarget = 0; wowNow = 0;
        if (c.w1 == 5 || c.w2 == 5)
            for (int o = 0; o < 2; ++o)
                for (int k = 0; k < 7; ++k)
                {
                    auto& st = ks[(size_t) o][(size_t) k];
                    std::fill (st.buf.begin(), st.buf.end(), 0.f);
                    st.w = 0; st.lp = 0; st.exLp = 0;
                    st.exLeft = (int) ((float) getSampleRate() / juce::jmax (20.f, targetFreq)) + 1;
                }
        const float sr = (float) getSampleRate();
        amp.setSampleRate (sr);
        amp.setParameters ({ juce::jmax (0.001f, c.aa + shared.attackAdd), c.ad, c.as, juce::jmax (0.005f, c.ar * shared.releaseMul) });
        fenv.setSampleRate (sr);
        fenv.setParameters ({ juce::jmax (0.001f, c.fa), c.fd, c.fs, juce::jmax (0.005f, c.fr) });
        amp.noteOn(); fenv.noteOn();
    }

    void renderCustom (juce::AudioBuffer<float>& out, int start, int num)
    {
        if (! isVoiceActive()) return;
        const auto& c = shared.cp;
        const float sr = (float) getSampleRate();
        auto* L = out.getWritePointer (0);
        auto* R = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;
        const int n = juce::jlimit (1, 7, c.uni);
        const float half = (n - 1) * 0.5f;
        const float glideCoef = c.glide > 0.001f ? 1.f - std::exp (-1.f / (c.glide * 0.5f * sr)) : 1.f;
        const float ksFb = 0.982f + 0.0172f * c.kdec, ksDamp = 0.3f + 0.6f * c.kdec;
        const int holdLen = c.crush > 0.001f ? 1 + (int) (c.crush * c.crush * 22.f) : 1;
        const float levels = c.crush > 0.001f ? std::pow (2.f, 14.f - c.crush * 10.f) : 0.f;
        const float ratio1 = std::pow (2.f, (float) c.o1);
        const float ratio2 = std::pow (2.f, (float) c.o2 + c.semi / 12.f + c.fine / 1200.f);
        const float g = (0.35f + 0.65f * velocity) * 0.36f * c.level / std::sqrt ((float) n);
        float fe = 0.f;

        for (int i = start; i < start + num; ++i)
        {
            curFreq += (targetFreq - curFreq) * glideCoef;
            lfo += c.lrate / sr; if (lfo >= 1.f) lfo -= 1.f;
            const float lv = std::sin (kTwoPi * lfo);
            float semis = c.ltgt == 0 ? lv * c.ldepth : 0.f;
            if ((counter & 15) == 0 && c.wow > 0.001f)
            {
                // cinta gastada: vaivén lento + temblor al azar
                wowPh += wowRate * 16.f / sr; if (wowPh >= 1.f) wowPh -= 1.f;
                if (rng.nextFloat() < 0.02f) flutTarget = rng.nextFloat() * 2.f - 1.f;
                flut += (flutTarget - flut) * 0.02f;
                wowNow = c.wow * (0.28f * std::sin (kTwoPi * wowPh) + 0.12f * flut);
            }
            semis += wowNow;
            if (std::abs (c.penv) > 0.01f) semis += c.penv * std::exp (-age / (juce::jmax (0.003f, c.pdec) * sr));
            const float pitchMul = semis != 0.f ? std::pow (2.f, semis / 12.f) : 1.f;
            age += 1.f;

            if ((counter++ & 15) == 0)
            {
                fe = fenv.getNextSample();
                float cut = c.cut * std::pow (2.f, c.fenv * fe * 6.f) * shared.toneMul;
                if (c.ltgt == 1) cut *= std::pow (2.f, lv * c.ldepth * 3.f);
                const float q = 0.5f + c.res * 11.f;
                fL.set (cut, q, sr); fR.set (cut, q, sr);
            }

            const float f1 = curFreq * ratio1 * pitchMul, f2 = curFreq * ratio2 * pitchMul;
            float l = 0, r = 0;
            for (int k = 0; k < n; ++k)
            {
                const float off = n > 1 ? ((float) k - half) / half : 0.f;
                const float dmul = std::pow (2.f, off * c.det * 50.f / 1200.f);
                const float dt1 = f1 * dmul / sr, dt2 = f2 * dmul / sr;
                const float s2 = c.w2 == 5 ? ksTick (ks[1][(size_t) k], dt2 * sr, sr, ksFb, ksDamp) : wave (c.w2, u2[(size_t) k], dt2);
                float ph1 = u1[(size_t) k];
                if (c.fm > 0.001f) { ph1 += c.fm * 1.5f * s2; ph1 -= std::floor (ph1); }
                const float s1 = c.w1 == 5 ? ksTick (ks[0][(size_t) k], dt1 * sr, sr, ksFb, ksDamp) : wave (c.w1, ph1, dt1);
                const float v = (1.f - c.mix) * s1 + c.mix * s2;
                const float pan = n > 1 ? 0.5f + 0.45f * off : 0.5f;
                l += v * (1.f - pan) * 1.4f; r += v * pan * 1.4f;
                u1[(size_t) k] += dt1; if (u1[(size_t) k] >= 1.f) u1[(size_t) k] -= 1.f;
                u2[(size_t) k] += dt2; if (u2[(size_t) k] >= 1.f) u2[(size_t) k] -= 1.f;
            }
            const float sub = c.sub * std::sin (kTwoPi * subPh) * std::sqrt ((float) n);
            subPh += f1 * 0.5f / sr; if (subPh >= 1.f) subPh -= 1.f;
            const float nz = c.noise * (rng.nextFloat() * 2.f - 1.f) * 0.5f * std::sqrt ((float) n);
            l += sub + nz; r += sub + nz;

            l = fL.process (l, c.ftype); r = fR.process (r, c.ftype);
            if (c.drive > 0.001f)
            {
                const float dg = 1.f + c.drive * 8.f, norm = 1.f / std::tanh (dg);
                l = std::tanh (l * dg) * norm; r = std::tanh (r * dg) * norm;
            }
            if (holdLen > 1 || levels > 0.f)
            {
                // lo-fi: baja la frecuencia de muestreo y los bits
                if (holdCount++ % holdLen == 0) { holdL = l; holdR = r; }
                l = holdL; r = holdR;
                if (levels > 0.f) { l = std::round (l * levels) / levels; r = std::round (r * levels) / levels; }
            }
            float a = amp.getNextSample();
            if (c.ltgt == 2) a *= 1.f - c.ldepth * 0.5f * (1.f + lv);
            L[i] += l * a * g;
            if (R) R[i] += r * a * g;
            if (! amp.isActive()) { clearCurrentNote(); break; }
        }
    }

    // cuerda pulsada (Karplus-Strong)
    struct KsState { std::array<float, 2048> buf {}; int w = 0; float lp = 0, exLp = 0; int exLeft = 0; };
    float ksTick (KsState& st, float freq, float sr, float fb, float damp)
    {
        const float d = juce::jlimit (2.f, 2040.f, sr / juce::jmax (20.f, freq));
        float rp = (float) st.w - d; if (rp < 0.f) rp += 2048.f;
        const int i0 = (int) rp; const float fr = rp - (float) i0;
        const float y = st.buf[(size_t) (i0 & 2047)] * (1.f - fr) + st.buf[(size_t) ((i0 + 1) & 2047)] * fr;
        st.lp += damp * (y - st.lp);
        float ex = 0.f;
        if (st.exLeft > 0) { --st.exLeft; st.exLp += 0.55f * ((rng.nextFloat() * 2.f - 1.f) * (0.5f + 0.5f * velocity) - st.exLp); ex = st.exLp; }
        st.buf[(size_t) st.w] = st.lp * fb + ex;
        st.w = (st.w + 1) & 2047;
        return y * 1.6f;
    }
    std::array<std::array<KsState, 7>, 2> ks {};
    float age = 0, wowPh = 0, wowRate = 0.6f, flut = 0, flutTarget = 0, wowNow = 0, holdL = 0, holdR = 0;
    int holdCount = 0;

    bool custom = false;
    std::array<float, 7> u1 {}, u2 {};
    float subPh = 0, curFreq = 440, targetFreq = 440;
    Svf fL, fR;

    const SynthShared& shared;
    const PresetDef* def = nullptr;
    juce::ADSR amp, fenv;
    Svf filter;
    std::array<float, 4> phases {};
    float modPhase = 0, freq = 440, velocity = 1, pan = 0.5f, time = 0, lfo = 0;
    uint32_t counter = 0;
    juce::Random rng;
};

struct BassSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

class BassVoice : public juce::SynthesiserVoice
{
public:
    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<BassSound*> (s) != nullptr; }
    void startNote (int note, float vel, juce::SynthesiserSound*, int) override
    {
        freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        velocity = vel; phase = 0; filter.reset();
        amp.setSampleRate (getSampleRate());
        amp.setParameters ({ 0.003f, 0.35f, 0.85f, 0.12f });
        amp.noteOn();
        filter.set (650.f, 0.8f, (float) getSampleRate());
    }
    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) amp.noteOff(); else { amp.reset(); clearCurrentNote(); }
    }
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}
    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;
        const float dt = freq / (float) getSampleRate();
        const float g = (0.4f + 0.6f * velocity) * 0.35f;
        for (int i = start; i < start + num; ++i)
        {
            float saw = 2.f * phase - 1.f - polyBlep (phase, dt);
            float x = std::sin (kTwoPi * phase) + 0.3f * filter.lp (saw);
            phase += dt; if (phase >= 1.f) phase -= 1.f;
            x = std::tanh (x * 1.2f) * amp.getNextSample() * g;
            for (int c = 0; c < out.getNumChannels(); ++c) out.addSample (c, i, x);
            if (! amp.isActive()) { clearCurrentNote(); break; }
        }
    }
private:
    juce::ADSR amp; Svf filter;
    float freq = 55, velocity = 1, phase = 0;
};
} // namespace ohr
