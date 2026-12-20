// OhRightChords - motor de acordes (sin dependencias de JUCE, se puede testear aparte)
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ohr
{
enum ChordType { kNone = -1, kDim = 0, kMin, kMaj, kSus, kNumTypes };
enum ChordExt  { kExt6 = 0, kExtm7, kExtM7, kExt9, kNumExt };

struct Scale
{
    const char* name; // UTF-8
    std::array<int, 7> steps;
    int toRelativeMajor; // semitonos hasta la escala mayor relativa (para elegir # o b)
};

inline const std::array<Scale, 7>& scales()
{
    static const std::array<Scale, 7> s { {
        { "Mayor",                    { 0, 2, 4, 5, 7, 9, 11 }, 0 },
        { "Menor",                    { 0, 2, 3, 5, 7, 8, 10 }, 3 },
        { "Menor arm\xc3\xb3nica",    { 0, 2, 3, 5, 7, 8, 11 }, 3 },
        { "D\xc3\xb3rica",            { 0, 2, 3, 5, 7, 9, 10 }, 10 },
        { "Frigia",                   { 0, 1, 3, 5, 7, 8, 10 }, 8 },
        { "Mixolidia",                { 0, 2, 4, 5, 7, 9, 10 }, 5 },
        { "Lidia",                    { 0, 2, 4, 6, 7, 9, 11 }, 7 },
    } };
    return s;
}

struct Chord
{
    int root = -1;               // nota MIDI de la fundamental
    std::vector<int> intervals;  // semitonos desde la fundamental, ordenados
};

inline void sortUnique (std::vector<int>& v)
{
    std::sort (v.begin(), v.end());
    v.erase (std::unique (v.begin(), v.end()), v.end());
}

// Acorde manual: botón de tipo + extensiones (como en el Orchid)
inline std::vector<int> manualIntervals (int type, uint8_t ext)
{
    if (type == kNone && ext == 0)
        return { 0 }; // sin botones: nota sola
    const int t = (type == kNone) ? kMaj : type;

    std::vector<int> v;
    switch (t)
    {
        case kDim: v = { 0, 3, 6 }; break;
        case kMin: v = { 0, 3, 7 }; break;
        case kSus: v = { 0, 5, 7 }; break;
        default:   v = { 0, 4, 7 }; break;
    }
    if (ext & (1 << kExt6))  v.push_back (9);
    if (ext & (1 << kExtm7)) v.push_back (t == kDim ? 9 : 10); // Dim + m7 = disminuido 7
    if (ext & (1 << kExtM7)) v.push_back (11);
    if (ext & (1 << kExt9))  v.push_back (14);
    sortUnique (v);
    return v;
}

// Varios tipos a la vez = "acordes secretos" (como el Orchid)
//   DIM+MAJ aug · DIM+MIN m7b5 · MAJ+SUS sus2 · MIN+MAJ m#5 · DIM+SUS cuartal (7sus4) · MIN+SUS m(add9)
//   tres o más tipos: power chord
inline std::vector<int> typeMaskIntervals (int mask, uint8_t ext, bool secret)
{
    mask &= 0xF;
    if (mask == 0) return { 0 }; // sin tipo: nota sola (las extensiones necesitan un tipo)
    int count = 0, first = -1;
    for (int i = 0; i < 4; ++i) if (mask & (1 << i)) { ++count; if (first < 0) first = i; }
    if (count == 1 || ! secret) return manualIntervals (first, ext);

    auto is = [mask] (int a, int b) { return mask == ((1 << a) | (1 << b)); };
    std::vector<int> v;
    if (is (kDim, kMaj))      v = { 0, 4, 8 };
    else if (is (kDim, kMin)) v = { 0, 3, 6, 10 };
    else if (is (kMaj, kSus)) v = { 0, 2, 7 };
    else if (is (kMin, kMaj)) v = { 0, 3, 8 };
    else if (is (kDim, kSus)) v = { 0, 5, 10 };
    else if (is (kMin, kSus)) v = { 0, 3, 7, 14 };
    else                      v = { 0, 7, 12 };

    if (ext & (1 << kExt6))  v.push_back (9);
    if (ext & (1 << kExtm7)) v.push_back (10);
    if (ext & (1 << kExtM7)) v.push_back (11);
    if (ext & (1 << kExt9))  v.push_back (14);
    sortUnique (v);
    return v;
}

inline int scaleOffset (const Scale& sc, int degree)
{
    int oct = degree >= 0 ? degree / 7 : -((-degree + 6) / 7);
    int idx = degree - oct * 7;
    return sc.steps[(size_t) idx] + 12 * oct;
}

// Nota cuantizada a la escala (hacia abajo) -> índice de grado
inline int scaleDegreeFloor (int rel, const Scale& sc)
{
    int d = 0;
    for (int i = 0; i < 7; ++i)
        if (sc.steps[(size_t) i] <= rel) d = i;
    return d;
}

// Modo tonalidad: cada tecla da el acorde diatónico correcto
inline Chord keyChord (int note, int keyRoot, const Scale& sc, uint8_t ext)
{
    const int rel = ((note - keyRoot) % 12 + 12) % 12;
    const int deg = scaleDegreeFloor (rel, sc);
    Chord c;
    c.root = note - rel + sc.steps[(size_t) deg];
    const int base = scaleOffset (sc, deg);
    auto iv = [&] (int d) { return scaleOffset (sc, deg + d) - base; };
    c.intervals = { 0, iv (2), iv (4) };
    if (ext & (1 << kExt6)) c.intervals.push_back (iv (5));
    if (ext & ((1 << kExtm7) | (1 << kExtM7))) c.intervals.push_back (iv (6));
    if (ext & (1 << kExt9)) c.intervals.push_back (iv (8));
    sortUnique (c.intervals);
    return c;
}

// Voicing: + sube la nota más grave una octava, - baja la más aguda
inline void applyVoicing (std::vector<int>& notes, int voicing)
{
    std::sort (notes.begin(), notes.end());
    if (notes.size() < 2) return;
    for (int i = 0; i < voicing; ++i)
    {
        notes.front() += 12;
        std::sort (notes.begin(), notes.end());
    }
    for (int i = 0; i < -voicing; ++i)
    {
        notes.back() -= 12;
        std::sort (notes.begin(), notes.end());
    }
}

inline uint32_t intervalMask (const std::vector<int>& iv)
{
    uint32_t m = 0;
    for (int i : iv)
        if (i >= 0 && i < 32) m |= (1u << i);
    return m;
}

inline bool keyPrefersFlats (int keyRoot, int scaleIndex)
{
    const int relMaj = (keyRoot + scales()[(size_t) scaleIndex].toRelativeMajor) % 12;
    return relMaj == 5 || relMaj == 10 || relMaj == 3 || relMaj == 8 || relMaj == 1 || relMaj == 6;
}

// spelling: 0 = por defecto (Db Eb F# Ab Bb), 1 = sostenidos, 2 = bemoles
inline std::string noteName (int pc, int spelling = 0)
{
    static const char* def[12]   = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    static const char* sharp[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flat[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    pc = ((pc % 12) + 12) % 12;
    return spelling == 1 ? sharp[pc] : spelling == 2 ? flat[pc] : def[pc];
}

// Nombre del acorde a partir de sus intervalos. Devuelve sólo el sufijo (p. ej. "m7", "maj9").
inline std::string chordSuffix (uint32_t mask)
{
    if (mask & (1u << 12)) { mask &= ~(1u << 12); mask |= 1u; } // octava = fundamental
    auto has = [mask] (int i) { return ((mask >> i) & 1u) != 0; };
    const bool maj3 = has (4), min3 = has (3) && ! has (4);
    const bool b5 = has (6), p5 = has (7), s5 = has (8);
    const bool sus4 = has (5) && ! maj3 && ! min3;
    const bool sus2 = has (2) && ! maj3 && ! min3 && ! sus4;
    const bool m7 = has (10), M7 = has (11);
    const bool six = has (9);
    const bool nine = has (14) || (has (2) && (maj3 || min3 || sus4));

    if (mask == 1u) return "";            // nota sola
    if (mask == ((1u << 0) | (1u << 7))) return "5";

    // familia disminuida
    if (min3 && b5 && ! p5)
    {
        std::string s = six ? "dim7" : m7 ? "m7b5" : "dim";
        if (M7) s += "(maj7)";
        if (nine) s += "(add9)";
        return s;
    }

    std::string s;
    if (min3) s = "m";
    if (min3 && s5 && ! p5) s = "m#5";
    if (maj3 && s5 && ! p5) s = "aug";

    std::string seventh;
    if (M7) seventh = "maj7";
    else if (m7) seventh = "7";
    if (nine && ! seventh.empty())
        seventh.replace (seventh.find ('7'), 1, "9");

    if (! seventh.empty())
    {
        if (min3 && M7) s += "(" + seventh + ")";
        else s += seventh;
        if (six) s += "(add13)";
    }
    else if (six)
        s += nine ? "6/9" : "6";
    else if (nine)
        s += min3 ? "(add9)" : "add9";

    if (sus4) s += "sus4";
    if (sus2) s += "sus2";
    if (! maj3 && ! min3 && ! sus4 && ! sus2 && s.empty()) s = "5";
    return s;
}
} // namespace ohr
