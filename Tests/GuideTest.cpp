#include "../Source/ChordGuide.h"
#include <cstdio>
using namespace ohr;

static const char* lv[3] = { "seguro", "color", "sorpresa" };

static void show (int root, uint32_t mask, KeyGuess k)
{
    std::printf ("\n%s%s en %s %s:\n", noteName (root).c_str(), chordSuffix (mask).c_str(), noteName (k.tonic).c_str(), k.minor ? "menor" : "mayor");
    for (auto& s : suggest (root, mask, k))
        std::printf ("  %-9s %-10s %-8s %s\n", lv[s.level], s.name.c_str(), s.roman.c_str(), s.how.c_str());
}

int main()
{
    int fails = 0;
    KeyTracker kt;
    // Am9 -> Fmaj7 -> Dm7 -> E7  => debería decir La menor
    kt.addChord (9, intervalMask (typeMaskIntervals (2, 10, true)));
    kt.addChord (5, intervalMask (typeMaskIntervals (4, 4, true)));
    kt.addChord (2, intervalMask (typeMaskIntervals (2, 2, true)));
    kt.addChord (4, intervalMask (typeMaskIntervals (4, 2, true)));
    auto k = kt.guess();
    std::printf ("tonalidad: %s %s\n", noteName (k.tonic).c_str(), k.minor ? "menor" : "mayor");
    if (! (k.tonic == 9 && k.minor)) { std::printf ("FALLA tonalidad\n"); ++fails; }

    KeyTracker kt2; // C G Am F => Do mayor
    kt2.addChord (0, intervalMask (manualIntervals (kMaj, 0)));
    kt2.addChord (7, intervalMask (manualIntervals (kMaj, 0)));
    kt2.addChord (9, intervalMask (manualIntervals (kMin, 0)));
    kt2.addChord (5, intervalMask (manualIntervals (kMaj, 0)));
    auto k2 = kt2.guess();
    std::printf ("tonalidad 2: %s %s\n", noteName (k2.tonic).c_str(), k2.minor ? "menor" : "mayor");
    if (! (k2.tonic == 0 && ! k2.minor)) { std::printf ("FALLA tonalidad 2\n"); ++fails; }

    show (9, intervalMask (typeMaskIntervals (2, 10, true)), { 9, true });
    show (0, intervalMask (manualIntervals (kMaj, 0)), { 0, false });
    show (7, intervalMask (manualIntervals (kMaj, 1 << kExtm7)), { 0, false });

    auto s = suggest (9, intervalMask (typeMaskIntervals (2, 10, true)), { 9, true });
    int c[3] = {};
    for (auto& x : s) c[x.level]++;
    if (c[0] != 3 || c[1] != 3 || c[2] != 3) { std::printf ("FALLA cantidad %d %d %d\n", c[0], c[1], c[2]); ++fails; }
    std::printf (fails ? "%d FALLAS\n" : "\nGuia OK\n", fails);
    return fails;
}
