#include "../Source/Inspire.h"
#include <cstdio>
using namespace ohr;
int main()
{
    Inspirer in (7);
    KeyGuess k { 2, true }; // re menor
    for (int m = 0; m < (int) moods().size(); ++m)
    {
        auto p = in.roll (m, 4, k, {});
        std::printf ("%-12s", moods()[(size_t) m].name);
        for (auto& c : p) std::printf (" %s", c.name.c_str());
        std::printf ("\n");
    }
    auto p = in.roll (2, 8, k, {});
    p[0].locked = true; p[2].locked = true;
    auto q = in.roll (2, 8, k, p);
    std::printf ("8 compases: "); for (auto& c : p) std::printf (" %s", c.name.c_str()); std::printf ("\n");
    std::printf ("re-tirado:  "); for (auto& c : q) std::printf (" %s%s", c.name.c_str(), c.locked ? "*" : ""); std::printf ("\n");
    for (int i = 0; i < 4; ++i) { q = in.vary (q, k, 2); std::printf ("variado:    "); for (auto& c : q) std::printf (" %s(%.1f)", c.name.c_str(), c.len); std::printf ("\n"); }
    std::printf ("voicing: "); for (auto& c : q) { std::printf ("["); for (int n : c.notes) std::printf ("%d ", n); std::printf ("] "); } std::printf ("\n");
}
