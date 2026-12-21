#pragma once
// Dado de progresiones: moods, generación, variaciones y voicings que se enlazan
#include "ChordGuide.h"
#include <random>
#include <algorithm>
#include <string>
#include <vector>
#include <sstream>

namespace ohr
{

struct GenChord
{
    int rootPc = 0, mask = 0, ext = 0;
    double start = 0, len = 4;
    std::vector<int> notes;
    std::string name;
    bool locked = false;
};

struct Mood { const char* name; const char* label; float color; std::vector<const char*> templates; };

// Plantillas en semitonos desde la tónica MENOR (0 = i). Cada acorde ocupa un compás;
// "a/b" en un compás = dos acordes de medio compás.
inline const std::vector<Mood>& moods()
{
    static const std::vector<Mood> m = {
        { "oscuro", "oscuro", 0.25f, {
            "0:m 8:M 10:M 0:m", "0:m9 5:m7 8:M7 7:m", "0:m 1:M 0:m 1:M7", "0:madd9 8:M7 5:m7 7:7",
            "0:m 3:M 8:M 7:m", "0:m 0:m 8:M 10:sus", "0:m 6:dim 5:m 8:M", "0:m 5:m 1:M 7:7sus" } },
        { "nostalgico", "nost\xc3\xa1lgico", 0.7f, {
            "8:M7 10:6 0:m9 0:m7", "3:M9 10:add9 8:M7 7:m7", "8:M 3:M 10:M 0:m", "5:m9 10:9 3:M7 8:M7",
            "0:m7 5:m9 10:9 3:M7", "8:M7 7:m7 5:m9 3:M9", "3:add9 7:m7 8:M7 10:7sus" } },
        { "toliver", "toliver", 0.85f, {
            "3:M9 8:M7 5:m9 10:7sus", "0:m9 8:M7 3:69 10:9", "8:M9 7:m7 5:m9 4:M7", "3:M7 3:m6 0:m9 8:M7",
            "0:m9 11:M7 8:M9 7:7sus", "5:m9 8:M7/7:m7 3:M9 10:add9", "8:M7 1:M7 0:m9 0:m7" } },
        { "travis", "travis", 0.4f, {
            "0:m 8:M 1:M 0:m", "0:m 8:aug 5:m 7:m#5", "0:5 3:5 10:5 8:5", "0:mM7 8:M7 6:dim 7:7",
            "0:m 11:dim 8:M 1:M7", "0:madd9 5:m 8:M 7:7sus", "0:m 0:m/1:M 8:M 7:sus" } },
        { "rage", "rage", 0.1f, {
            "0:5 8:5 10:5 7:5", "0:m 3:M 10:M 8:M", "0:m 1:M 0:m 8:M", "0:5 0:5 10:5 8:5",
            "0:m 8:M 3:M 10:M", "0:m/3:M 8:M/10:M 0:m 7:m" } },
        { "rnb", "r&b", 0.95f, {
            "5:m9 10:9 3:M9 0:m9", "8:M9 7:m7 0:m9 0:m9", "3:M7 2:m7b5 7:7 0:m9", "5:m9 7:7sus 0:m9 8:M7",
            "0:m9 5:9 3:M9 8:M7", "10:9 3:M9 2:m7b5 7:7" } },
    };
    return m;
}


// símbolo -> botones (tipo + extensión)
inline void parseSymbol (const std::string& s, int& mask, int& ext)
{
    const int Dm = 1 << kDim, Mi = 1 << kMin, Ma = 1 << kMaj, Su = 1 << kSus;
    const int E6 = 1 << kExt6, Em7 = 1 << kExtm7, EM7 = 1 << kExtM7, E9 = 1 << kExt9;
    struct Sym { const char* s; int m, e; };
    static const Sym table[] = {
        { "m", Mi, 0 }, { "m7", Mi, Em7 }, { "m9", Mi, Em7 | E9 }, { "madd9", Mi, E9 }, { "m6", Mi, E6 },
        { "mM7", Mi, EM7 }, { "M", Ma, 0 }, { "M7", Ma, EM7 }, { "M9", Ma, EM7 | E9 }, { "add9", Ma, E9 },
        { "7", Ma, Em7 }, { "9", Ma, Em7 | E9 }, { "6", Ma, E6 }, { "69", Ma, E6 | E9 }, { "sus", Su, 0 },
        { "7sus", Su, Em7 }, { "dim", Dm, 0 }, { "dim7", Dm, Em7 }, { "m7b5", Dm | Mi, 0 }, { "aug", Dm | Ma, 0 },
        { "m#5", Mi | Ma, 0 }, { "5", Dm | Mi | Ma, 0 },
    };
    mask = Mi; ext = 0;
    for (auto& t : table) if (s == t.s) { mask = t.m; ext = t.e; return; }
}

// de las notas/intervalos de un acorde grabado a botones (aproximado)
inline void fromIntervalMask (uint32_t im, int& mask, int& ext)
{
    auto has = [im] (int i) { return ((im >> i) & 1u) || ((im >> (i + 12)) & 1u); };
    mask = 0; ext = 0;
    if (has (3) && has (6)) mask = 1 << kDim;
    else if (has (3)) mask = 1 << kMin;
    else if (has (4)) mask = 1 << kMaj;
    else if (has (5)) mask = 1 << kSus;
    else if (has (7)) mask = (1 << kDim) | (1 << kMin) | (1 << kMaj);
    else mask = 1 << kMaj;
    if (has (9)) ext |= 1 << kExt6;
    if (has (10)) ext |= 1 << kExtm7;
    if (has (11)) ext |= 1 << kExtM7;
    if (has (2)) ext |= 1 << kExt9;
}

inline std::string chordName (int rootPc, int mask, int ext, bool flats)
{
    return noteName (rootPc, flats ? 2 : 1) + chordSuffix (intervalMask (typeMaskIntervals (mask, (uint8_t) ext, true)));
}

// voicing que se mueve lo menos posible desde el acorde anterior
inline std::vector<int> voiceLead (int rootPc, int mask, int ext, const std::vector<int>& prev, int centre = 60)
{
    const auto iv = typeMaskIntervals (mask, (uint8_t) ext, true);
    double target = centre;
    if (! prev.empty()) { target = 0; for (int n : prev) target += n; target /= (double) prev.size(); target = 0.6 * target + 0.4 * centre; }
    std::vector<int> best; double bestCost = 1e9;
    for (int base = 36 + rootPc; base <= 60 + rootPc; base += 12)
        for (int inv = 0; inv < (int) iv.size(); ++inv)
        {
            std::vector<int> n;
            for (int i : iv) n.push_back (base + i);
            for (int k = 0; k < inv; ++k) { std::sort (n.begin(), n.end()); n.front() += 12; }
            std::sort (n.begin(), n.end());
            if (n.front() < 45 || n.back() > 81) continue;
            double mean = 0; for (int x : n) mean += x; mean /= (double) n.size();
            double cost = std::abs (mean - target);
            if (! prev.empty())
                for (int x : n) { int d = 99; for (int p : prev) d = std::min (d, std::abs (x - p)); cost += 0.35 * d; }
            if (cost < bestCost) { bestCost = cost; best = n; }
        }
    if (best.empty()) for (int i : iv) best.push_back (48 + rootPc + i);
    return best;
}

class Inspirer
{
public:
    explicit Inspirer (unsigned seed = std::random_device{}()) : rng (seed) {}

    // tira una progresión nueva; respeta los acordes fijados
    std::vector<GenChord> roll (int moodIndex, int bars, const KeyGuess& key, const std::vector<GenChord>& current)
    {
        const auto& md = moods()[(size_t) std::clamp (moodIndex, 0, (int) moods().size() - 1)];
        const int tonic = key.minor ? key.tonic : (key.tonic + 9) % 12; // tónica menor (relativa si es mayor)
        std::vector<GenChord> out;
        int bar = 0;
        std::string prevTemplate;
        while (bar < bars)
        {
            std::string t = md.templates[pick ((int) md.templates.size())];
            if (t == prevTemplate && md.templates.size() > 1) t = md.templates[pick ((int) md.templates.size())];
            prevTemplate = t;
            std::istringstream ss (t);
            std::string tok;
            while (ss >> tok && bar < bars)
            {
                // "a/b" = dos acordes de medio compás
                std::vector<std::string> parts;
                size_t p0 = 0, p;
                while ((p = tok.find ('/', p0)) != std::string::npos) { parts.push_back (tok.substr (p0, p - p0)); p0 = p + 1; }
                parts.push_back (tok.substr (p0));
                const double len = 4.0 / (double) parts.size();
                for (size_t i = 0; i < parts.size(); ++i)
                {
                    const auto colon = parts[i].find (':');
                    GenChord c;
                    c.rootPc = (tonic + std::stoi (parts[i].substr (0, colon))) % 12;
                    parseSymbol (parts[i].substr (colon + 1), c.mask, c.ext);
                    colourise (c, md.color);
                    c.start = bar * 4.0 + (double) i * len;
                    c.len = len;
                    out.push_back (c);
                }
                ++bar;
            }
        }
        // segunda mitad de 8 compases: no exactamente igual a la primera
        if (bars >= 8)
            for (int k = 0; k < 2; ++k)
            {
                std::vector<int> idx;
                for (int i = 0; i < (int) out.size(); ++i) if (out[(size_t) i].start >= 16.0) idx.push_back (i);
                if (! idx.empty()) mutateOne (out, idx[(size_t) pick ((int) idx.size())], key, md.color);
            }
        // los fijados mandan en su lugar
        for (auto& l : current)
        {
            if (! l.locked) continue;
            out.erase (std::remove_if (out.begin(), out.end(), [&l] (const GenChord& g)
                       { return g.start < l.start + l.len - 0.01 && g.start + g.len > l.start + 0.01; }), out.end());
            out.push_back (l);
        }
        std::sort (out.begin(), out.end(), [] (const GenChord& a, const GenChord& b) { return a.start < b.start; });
        finish (out, key);
        return out;
    }

    // cambia 1 o 2 acordes no fijados
    std::vector<GenChord> vary (std::vector<GenChord> prog, const KeyGuess& key, int moodIndex)
    {
        const float color = moods()[(size_t) std::clamp (moodIndex, 0, (int) moods().size() - 1)].color;
        std::vector<int> free;
        for (int i = 0; i < (int) prog.size(); ++i) if (! prog[(size_t) i].locked) free.push_back (i);
        if (free.empty()) return prog;
        const int times = 1 + (prog.size() > 3 && chance (0.5f) ? 1 : 0);
        for (int k = 0; k < times && ! free.empty(); ++k)
        {
            const int which = free[(size_t) pick ((int) free.size())];
            const int op = pick (4);
            if (op == 3 && prog[(size_t) which].len >= 2.0) addPassing (prog, which, key);
            else mutateOne (prog, which, key, color, op);
            free.clear();
            for (int i = 0; i < (int) prog.size(); ++i) if (! prog[(size_t) i].locked) free.push_back (i);
        }
        std::sort (prog.begin(), prog.end(), [] (const GenChord& a, const GenChord& b) { return a.start < b.start; });
        for (auto& c : prog) if (! c.locked) c.notes.clear();
        finish (prog, key);
        return prog;
    }

private:
    std::mt19937 rng;
    int pick (int n) { return n <= 1 ? 0 : std::uniform_int_distribution<int> (0, n - 1) (rng); }
    bool chance (float p) { return std::uniform_real_distribution<float> (0.f, 1.f) (rng) < p; }

    void colourise (GenChord& c, float color)
    {
        const int Mi = 1 << kMin, Ma = 1 << kMaj;
        if (c.ext != 0 || ! (c.mask == Mi || c.mask == Ma)) return;
        if (! chance (color)) return;
        if (c.mask == Mi) c.ext = chance (0.5f) ? (1 << kExtm7) | (1 << kExt9) : (chance (0.5f) ? 1 << kExt9 : 1 << kExtm7);
        else c.ext = chance (0.5f) ? (1 << kExtM7) : (chance (0.5f) ? 1 << kExt9 : (1 << kExtM7) | (1 << kExt9));
    }

    void mutateOne (std::vector<GenChord>& prog, int i, const KeyGuess& key, float color, int op = -1)
    {
        auto& c = prog[(size_t) i];
        if (op < 0) op = pick (3);
        if (op == 0)
        {
            // sustituto: una sugerencia "con color" o "sorpresa" desde el acorde anterior
            const auto& prev = i > 0 ? prog[(size_t) i - 1] : prog.back();
            const auto sugs = suggest (prev.rootPc, intervalMask (typeMaskIntervals (prev.mask, (uint8_t) prev.ext, true)), key, true);
            std::vector<const Suggestion*> pool;
            for (auto& s : sugs) if (s.level >= 1) pool.push_back (&s);
            if (! pool.empty())
            {
                const auto* s = pool[(size_t) pick ((int) pool.size())];
                c.rootPc = s->rootPc; c.mask = s->typeMask; c.ext = s->ext;
            }
        }
        else if (op == 1)
        {
            // color: cambia la extensión
            const int opts[] = { 0, 1 << kExt9, 1 << kExtm7, 1 << kExtM7, (1 << kExtm7) | (1 << kExt9), (1 << kExtM7) | (1 << kExt9), 1 << kExt6 };
            int e; do { e = opts[pick (7)]; } while (e == c.ext);
            if ((c.mask & (1 << kMin)) && (e & (1 << kExtM7)) && ! chance (0.25f)) e = (e & ~(1 << kExtM7)) | (1 << kExtm7);
            c.ext = e;
            juce_unused_colour (color);
        }
        else
        {
            // cambio de tipo: mayor/menor/sus intercambiados
            const int Mi = 1 << kMin, Ma = 1 << kMaj, Su = 1 << kSus;
            if (c.mask == Mi) c.mask = chance (0.5f) ? Ma : Su;
            else if (c.mask == Ma) c.mask = chance (0.5f) ? Mi : Su;
            else c.mask = chance (0.5f) ? Mi : Ma;
        }
        c.notes.clear();
    }

    static void juce_unused_colour (float) {}

    // parte el acorde en dos y la segunda mitad lleva al siguiente (dominante o disminuido de paso)
    void addPassing (std::vector<GenChord>& prog, int i, const KeyGuess&)
    {
        auto c = prog[(size_t) i];
        const auto& next = prog[(size_t) ((i + 1) % (int) prog.size())];
        GenChord pass;
        pass.start = c.start + c.len / 2; pass.len = c.len / 2;
        if (chance (0.5f)) { pass.rootPc = (next.rootPc + 7) % 12; pass.mask = 1 << kMaj; pass.ext = 1 << kExtm7; }       // V7 del que sigue
        else { pass.rootPc = (next.rootPc + 11) % 12; pass.mask = 1 << kDim; pass.ext = 1 << kExtm7; }                    // dim7 de paso
        prog[(size_t) i].len = c.len / 2;
        prog[(size_t) i].notes.clear();
        prog.push_back (pass);
    }

    void finish (std::vector<GenChord>& prog, const KeyGuess& key)
    {
        const int relMajor = key.minor ? (key.tonic + 3) % 12 : key.tonic;
        const bool flats = relMajor == 0 || keyPrefersFlats (relMajor, 0);
        std::vector<int> prev;
        for (auto& c : prog)
        {
            if (c.notes.empty()) c.notes = voiceLead (c.rootPc, c.mask, c.ext, prev);
            c.name = chordName (c.rootPc, c.mask, c.ext, flats);
            prev = c.notes;
        }
    }
};

} // namespace ohr
