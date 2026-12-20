#include "../Source/ChordEngine.h"
#include <cstdio>
using namespace ohr;

static int fails = 0;
static void check (const std::string& got, const std::string& want, const char* what)
{
    if (got != want) { std::printf ("FALLA %s: '%s' (esperado '%s')\n", what, got.c_str(), want.c_str()); ++fails; }
}
static std::string nm (int root, const std::vector<int>& iv) { return noteName (root) + chordSuffix (intervalMask (iv)); }

int main()
{
    check (nm (0, manualIntervals (kMaj, 0)), "C", "C");
    check (nm (0, manualIntervals (kMin, 0)), "Cm", "Cm");
    check (nm (0, manualIntervals (kSus, 0)), "Csus4", "Csus4");
    check (nm (0, manualIntervals (kDim, 0)), "Cdim", "Cdim");
    check (nm (0, manualIntervals (kMaj, 1 << kExtM7)), "Cmaj7", "Cmaj7");
    check (nm (0, manualIntervals (kMaj, 1 << kExtm7)), "C7", "C7");
    check (nm (0, manualIntervals (kMin, 1 << kExtm7)), "Cm7", "Cm7");
    check (nm (0, manualIntervals (kMin, 1 << kExtM7)), "Cm(maj7)", "CmM7");
    check (nm (0, manualIntervals (kDim, 1 << kExtm7)), "Cdim7", "Cdim7");
    check (nm (0, manualIntervals (kMaj, (1 << kExtM7) | (1 << kExt9))), "Cmaj9", "Cmaj9");
    check (nm (0, manualIntervals (kMin, (1 << kExtm7) | (1 << kExt9))), "Cm9", "Cm9");
    check (nm (0, manualIntervals (kMaj, 1 << kExt9)), "Cadd9", "Cadd9");
    check (nm (0, manualIntervals (kMaj, 1 << kExt6)), "C6", "C6");
    check (nm (0, manualIntervals (kMaj, (1 << kExt6) | (1 << kExt9))), "C6/9", "C69");
    check (nm (0, manualIntervals (kSus, 1 << kExtm7)), "C7sus4", "C7sus4");
    check (nm (9, manualIntervals (kMin, 1 << kExtm7)), "Am7", "Am7");

    auto tm = [] (int m, int e) { return nm (0, typeMaskIntervals (m, (uint8_t) e, true)); };
    check (tm ((1 << kDim) | (1 << kMaj), 0), "Caug", "secreto aug");
    check (tm ((1 << kDim) | (1 << kMin), 0), "Cm7b5", "secreto m7b5");
    check (tm ((1 << kMaj) | (1 << kSus), 0), "Csus2", "secreto sus2");
    check (tm ((1 << kMin) | (1 << kMaj), 0), "Cm#5", "secreto m#5");
    check (tm ((1 << kDim) | (1 << kSus), 0), "C7sus4", "secreto cuartal");
    check (tm ((1 << kMin) | (1 << kSus), 0), "Cm(add9)", "secreto madd9");
    check (tm (7, 0), "C5", "power");
    check (tm (0, 1 << kExtm7), "C", "extension sola = nota sola");

    // modo tonalidad: C mayor, tocar D -> Dm ; E con m7 -> Em7 ; B -> Bdim ; G con 7 -> G7
    auto& maj = scales()[0];
    auto c1 = keyChord (62, 0, maj, 0);        check (nm (c1.root, c1.intervals), "Dm", "key D");
    auto c2 = keyChord (64, 0, maj, 1 << kExtm7); check (nm (c2.root, c2.intervals), "Em7", "key Em7");
    auto c3 = keyChord (71, 0, maj, 0);        check (nm (c3.root, c3.intervals), "Bdim", "key B");
    auto c4 = keyChord (67, 0, maj, 1 << kExtM7); check (nm (c4.root, c4.intervals), "G7", "key G7");
    auto c5 = keyChord (61, 0, maj, 0);        check (nm (c5.root, c5.intervals), "C", "key C# -> C");
    auto c6 = keyChord (60, 0, maj, 1 << kExtM7); check (nm (c6.root, c6.intervals), "Cmaj7", "key Cmaj7");
    // A menor armónica: E -> E (mayor) con 7 -> E7
    auto& harm = scales()[2];
    auto c7 = keyChord (64, 9, harm, 1 << kExtm7); check (nm (c7.root, c7.intervals), "E7", "harm E7");

    std::vector<int> v { 60, 64, 67 };
    applyVoicing (v, 1); check (std::to_string (v[0]) + "," + std::to_string (v[2]), "64,72", "voicing +1");
    applyVoicing (v, -2); check (std::to_string (v[0]) + "," + std::to_string (v[2]), "55,64", "voicing -2");

    std::printf (fails ? "%d fallas\n" : "Motor de acordes OK\n", fails);
    return fails;
}
