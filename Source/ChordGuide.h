// OhRightChords - guía de composición: detecta la tonalidad y sugiere el próximo acorde
#pragma once
#include "ChordEngine.h"
#include <cmath>

namespace ohr
{
struct Suggestion
{
    int rootPc = 0;
    int typeMask = 0;     // bits Dim Min Maj Sus
    int ext = 0;          // bits 6 m7 M7 9
    int level = 0;        // 0 seguro, 1 con color, 2 sorpresa
    std::string name, roman, how;
};

struct KeyGuess { int tonic = 9; bool minor = true; };

// Tonalidad a partir de las notas tocadas (perfiles de Krumhansl-Kessler)
class KeyTracker
{
public:
    void addChord (int rootPc, uint32_t mask)
    {
        for (auto& h : hist) h *= 0.82f;
        for (int i = 0; i < 24; ++i)
            if ((mask >> i) & 1u) hist[(size_t) ((rootPc + i) % 12)] += (i == 0 ? 1.5f : 1.f);
        ++count;
    }
    bool hasData() const { return count > 0; }
    void reset() { hist.fill (0.f); count = 0; }

    KeyGuess guess() const
    {
        static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
        static const float mnr[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
        KeyGuess best; float bestR = -2.f;
        for (int mode = 0; mode < 2; ++mode)
            for (int t = 0; t < 12; ++t)
            {
                const float* prof = mode ? mnr : maj;
                float mx = 0, my = 0;
                for (int i = 0; i < 12; ++i) { mx += hist[(size_t) ((t + i) % 12)]; my += prof[i]; }
                mx /= 12.f; my /= 12.f;
                float sxy = 0, sxx = 0, syy = 0;
                for (int i = 0; i < 12; ++i)
                {
                    const float dx = hist[(size_t) ((t + i) % 12)] - mx, dy = prof[i] - my;
                    sxy += dx * dy; sxx += dx * dx; syy += dy * dy;
                }
                const float r = sxx > 0 ? sxy / std::sqrt (sxx * syy) : -1.f;
                if (r > bestR + 1e-4f) { bestR = r; best = { t, mode == 1 }; }
            }
        return best;
    }
private:
    std::array<float, 12> hist {};
    int count = 0;
};

inline const char* pcLower (int pc)
{
    static const char* n[12] = { "c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b" };
    return n[((pc % 12) + 12) % 12];
}

inline std::string howTo (int rootPc, int mask, int ext)
{
    static const char* t[4] = { "dim", "min", "maj", "sus" };
    static const char* e[4] = { "6", "m7", "M7", "9" };
    std::string s = pcLower (rootPc);
    for (int i = 0; i < 4; ++i) if (mask & (1 << i)) s += std::string (" + ") + t[i];
    for (int i = 0; i < 4; ++i) if (ext & (1 << i)) s += std::string (" + ") + e[i];
    return s;
}

inline std::string romanFor (int rootPc, const KeyGuess& k, int mask)
{
    static const char* majT[12] = { "I", "bII", "II", "bIII", "III", "IV", "bV", "V", "bVI", "VI", "bVII", "VII" };
    static const char* minT[12] = { "I", "bII", "II", "III", "#III", "IV", "bV", "V", "VI", "#VI", "VII", "#VII" };
    const int deg = ((rootPc - k.tonic) % 12 + 12) % 12;
    std::string r = k.minor ? minT[deg] : majT[deg];
    const bool lower = (mask & (1 << kMin)) || (mask & (1 << kDim));
    if (lower)
        for (auto& ch : r) if (ch == 'I' || ch == 'V') ch = (char) (ch + 32);
    if ((mask & (1 << kDim)) && ! (mask & (1 << kMin))) r += "\xc2\xb0";
    return r;
}

// Sugerencias para después del acorde actual
inline std::vector<Suggestion> suggest (int curRoot, uint32_t curMask, const KeyGuess& k, bool secret = true)
{
    // nivel de "color" del acorde actual: tríada, con 7ma o con 9na
    const bool has7 = ((curMask >> 10) & 1u) || ((curMask >> 11) & 1u) || ((curMask >> 9) & 1u);
    const bool has9 = ((curMask >> 14) & 1u) != 0;
    const int E6 = 1 << kExt6, Em7 = 1 << kExtm7, EM7 = 1 << kExtM7, E9 = 1 << kExt9;
    const int TDim = 1 << kDim, TMin = 1 << kMin, TMaj = 1 << kMaj, TSus = 1 << kSus;

    struct Deg { int semis; int quality; };  // quality: 0 maj7, 1 m7, 2 dom7, 3 m7b5
    static const Deg majorKey[7] = { { 0, 0 }, { 2, 1 }, { 4, 1 }, { 5, 0 }, { 7, 2 }, { 9, 1 }, { 11, 3 } };
    static const Deg minorKey[7] = { { 0, 1 }, { 2, 3 }, { 3, 0 }, { 5, 1 }, { 7, 1 }, { 8, 0 }, { 10, 2 } };
    static const int majNext[7][3] = { { 3, 4, 5 }, { 4, 6, 3 }, { 5, 3, 1 }, { 4, 0, 1 }, { 0, 5, 3 }, { 3, 1, 4 }, { 0, 2, 5 } };
    static const int minNext[7][3] = { { 5, 3, 6 }, { 4, 0, 6 }, { 5, 3, 6 }, { 0, 6, 4 }, { 0, 5, 2 }, { 6, 3, 2 }, { 2, 0, 5 } };
    const Deg* scale = k.minor ? minorKey : majorKey;

    auto spec = [&] (int quality, int& mask, int& ext)
    {
        ext = 0;
        switch (quality)
        {
            case 0: mask = TMaj; if (has7) ext |= EM7; break;
            case 1: mask = TMin; if (has7) ext |= Em7; break;
            case 2: mask = TMaj; if (has7) ext |= Em7; break;
            default: mask = has7 && secret ? (TDim | TMin) : TDim; break;
        }
        if (has9 && quality != 3) ext |= E9;
    };

    std::vector<Suggestion> out;
    auto add = [&] (int root, int mask, int ext, int level, const char* label = nullptr)
    {
        root = ((root % 12) + 12) % 12;
        Suggestion s { root, mask, ext, level, {}, {}, {} };
        const auto iv = typeMaskIntervals (mask, (uint8_t) ext, secret);
        if (root == ((curRoot % 12) + 12) % 12 && intervalMask (iv) == curMask) return;
        for (auto& o : out) if (o.rootPc == root && o.typeMask == mask && o.ext == ext) return;
        int count = 0; for (auto& o : out) if (o.level == level) ++count;
        if (count >= 3) return;
        s.name = noteName (root) + chordSuffix (intervalMask (iv));
        s.roman = label ? std::string (label) : romanFor (root, k, mask);
        s.how = howTo (root, mask, ext);
        out.push_back (s);
    };

    // grado del acorde actual dentro de la tonalidad
    const int rel = ((curRoot - k.tonic) % 12 + 12) % 12;
    int deg = -1;
    for (int i = 0; i < 7; ++i) if (scale[i].semis == rel) deg = i;

    // seguro: movimientos funcionales de la tonalidad
    const int* next = deg >= 0 ? (k.minor ? minNext[deg] : majNext[deg]) : nullptr;
    static const int fallbackMaj[3] = { 0, 3, 4 }, fallbackMin[3] = { 0, 5, 6 };
    if (! next) next = k.minor ? fallbackMin : fallbackMaj;
    for (int i = 0; i < 3; ++i)
    {
        int m, e; spec (scale[next[i]].quality, m, e);
        add (k.tonic + scale[next[i]].semis, m, e, 0);
    }
    for (int i = 0; i < 7 && (int) out.size() < 3; ++i)
    {
        int m, e; spec (scale[i].quality, m, e);
        add (k.tonic + scale[i].semis, m, e, 0);
    }

    // con color: préstamo modal, sus y sextas
    const int t = k.tonic;
    if (k.minor)
    {
        add (t + 5, TMaj, has7 ? Em7 : E6, 1);                  // IV dórico
        add (t + 7, TMaj, Em7, 1);                               // V7 armónico
        add (t + 10, TSus, has7 ? Em7 : 0, 1);                   // VII sus
        add (t, TMin, E6 | (has9 ? E9 : 0), 1);                  // i6
    }
    else
    {
        add (t + 5, TMin, has7 ? Em7 : 0, 1);                    // iv menor prestado
        add (t + 10, TMaj, has7 ? E6 : 0, 1);                    // bVII
        add (t + 7, TSus, Em7, 1);                               // V7sus
        add (t + 8, TMaj, EM7, 1);                               // bVI
    }

    // sorpresa: napolitano, mediante cromática, dominante secundaria
    add (t + 1, TMaj, EM7, 2);
    add (curRoot + 8, TMaj, EM7 | (has9 ? E9 : 0), 2, "mediante");
    if (! out.empty()) { const std::string tgt = "V/" + out[0].roman; add (out[0].rootPc + 7, TMaj, Em7 | E9, 2, tgt.c_str()); }
    add (curRoot + 4, TMaj, EM7, 2, "mediante");
    add (curRoot + 6, TMaj, Em7, 2, "sustituto");                             // sustituto tritonal
    return out;
}
} // namespace ohr
