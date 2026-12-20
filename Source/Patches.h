// Presets completos (sonido + acorde + estilo + bajo). Todos en modo cromático.
#pragma once
#include <array>

namespace ohr
{
struct Patch
{
    const char* group;
    const char* name;
    int sound; float tone, attack, release, chorus, reverb;
    int type; int ext;            // type -1 = nota sola (leads). ext: bit0=6 bit1=m7 bit2=M7 bit3=9
    int style; float speed; int rate, pattern;
    int bassMode, bassOct; float bassVol;
    int voicing;
    const char* extra;            // parámetros del sinte propio y del delay: "id=valor;..."
};

constexpr int E6 = 1, Em7 = 2, EM7 = 4, E9 = 8;

inline const std::array<Patch, 16>& patches()
{
    // estilo: 0 Normal 1 Strum 2 Strum 2 oct 3 Slop 4 Arpegio 5 Arpegio 2 oct 6 Harp
    // ondas: 0 sierra 1 cuadrada 2 seno 3 triángulo 4 pulso · lfo destino: 0 afinación 1 filtro 2 volumen
    // delay tiempo: 0 1/16 1 1/8 2 1/8. 3 1/4 4 1/4.
    static const std::array<Patch, 16> p { {
        { "INICIO",    "Inicial",          0, 0.50f, 0.00f, 0.50f, 0.30f, 0.25f, 2, 0,        0, 0.40f, 3, 0, 0, 1, 0.70f, 0, "" },

        { "(NITROUS)", "Nitro Dream",      6, 0.45f, 0.15f, 0.65f, 0.60f, 0.55f, 1, Em7 | E9, 1, 0.55f, 3, 0, 1, 1, 0.55f, 1, "" },
        { "(NITROUS)", "Late Night Keys",  7, 0.45f, 0.00f, 0.50f, 0.45f, 0.35f, 1, Em7 | E9, 3, 0.35f, 3, 0, 0, 1, 0.60f, 1, "" },
        { "(NITROUS)", "Purple Arp",       8, 0.55f, 0.00f, 0.55f, 0.35f, 0.45f, 2, EM7 | E9, 5, 0.40f, 3, 2, 1, 2, 0.50f, 0, "dly_mix=0.15;dly_time=2" },
        { "(NITROUS)", "Le Mans Strings",  9, 0.50f, 0.20f, 0.60f, 0.55f, 0.50f, 2, EM7,      3, 0.25f, 3, 0, 1, 1, 0.50f, -1, "" },
        { "(NITROUS)", "Psych Harp",       5, 0.50f, 0.00f, 0.60f, 0.40f, 0.60f, 1, Em7 | E9, 6, 0.60f, 3, 0, 0, 1, 0.60f, 0, "" },
        { "(NITROUS)", "Smoke Sus",        1, 0.40f, 0.10f, 0.60f, 0.70f, 0.50f, 3, Em7,      0, 0.40f, 3, 0, 1, 1, 0.60f, 0, "" },
        { "(NITROUS)", "Club Stabs",       2, 0.60f, 0.00f, 0.35f, 0.20f, 0.30f, 1, Em7,      0, 0.40f, 1, 0, 1, 2, 0.70f, 1, "" },
        { "(NITROUS)", "Hazy Organ",       3, 0.35f, 0.00f, 0.50f, 0.60f, 0.45f, 2, E6 | E9,  1, 0.30f, 3, 0, 0, 1, 0.60f, 1, "" },

        { "LEADS \xc2\xb7 NITROUS", "Nitro Lead", 10, 0.50f, 0.f, 0.50f, 0.40f, 0.40f, -1, 0, 0, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=1;s_w2=0;s_fine=8;s_mix=0.35;s_uni=2;s_det=0.15;s_cut=2200;s_res=0.25;s_drive=0.2;s_fenv=0.25;"
          "s_aa=0.004;s_ad=0.8;s_as=0.7;s_ar=0.35;s_lrate=5.2;s_ltgt=0;s_ldepth=0.12;s_glide=0.18;s_mono=1;"
          "dly_mix=0.22;dly_time=2;dly_fb=0.35" },
        { "LEADS \xc2\xb7 NITROUS", "Orchid Glide", 10, 0.50f, 0.f, 0.50f, 0.50f, 0.55f, -1, 0, 0, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=3;s_w2=2;s_o2=1;s_fine=0;s_mix=0.25;s_uni=1;s_cut=3500;s_res=0.1;s_drive=0.05;s_fenv=0;"
          "s_aa=0.02;s_ad=1;s_as=0.85;s_ar=0.6;s_lrate=4.8;s_ltgt=0;s_ldepth=0.1;s_glide=0.3;s_mono=1;s_level=3;"
          "dly_mix=0.25;dly_time=3;dly_fb=0.4" },
        { "LEADS \xc2\xb7 NITROUS", "Retro Square", 10, 0.50f, 0.f, 0.50f, 0.55f, 0.30f, -1, 0, 0, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=4;s_w2=1;s_o2=-1;s_fine=4;s_mix=0.3;s_sub=0.3;s_uni=1;s_cut=1800;s_res=0.3;s_drive=0.15;s_fenv=0.4;"
          "s_fd=0.3;s_fs=0.2;s_aa=0.002;s_ad=0.4;s_as=0.6;s_ar=0.25;s_lrate=5.5;s_ldepth=0.06;s_glide=0.12;s_mono=1;"
          "dly_mix=0.2;dly_time=1;dly_fb=0.3" },

        { "LEADS \xc2\xb7 UTOPIA", "Utopia Dark", 10, 0.50f, 0.f, 0.50f, 0.30f, 0.55f, -1, 0, 0, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=0;s_w2=0;s_fine=-12;s_mix=0.5;s_sub=0.35;s_uni=7;s_det=0.45;s_cut=900;s_res=0.15;s_drive=0.35;s_fenv=0.35;"
          "s_fa=0.005;s_fd=1.2;s_fs=0.2;s_aa=0.01;s_ad=1;s_as=0.8;s_ar=0.8;s_lrate=0.3;s_ltgt=1;s_ldepth=0.15;s_level=4;"
          "dly_mix=0.18;dly_time=3;dly_fb=0.45" },
        { "LEADS \xc2\xb7 UTOPIA", "Rage Grit", 10, 0.50f, 0.f, 0.50f, 0.15f, 0.25f, -1, 0, 4, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=0;s_w2=1;s_fine=10;s_mix=0.4;s_uni=3;s_det=0.2;s_cut=1400;s_res=0.35;s_drive=0.7;s_fenv=0.6;"
          "s_fd=0.18;s_fs=0.1;s_aa=0.001;s_ad=0.25;s_as=0.3;s_ar=0.15;s_level=-2;"
          "dly_mix=0.15;dly_time=0;dly_fb=0.25" },
        { "LEADS \xc2\xb7 UTOPIA", "Jackboys Bell", 10, 0.50f, 0.f, 0.50f, 0.25f, 0.50f, -1, 0, 0, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=2;s_w2=2;s_o2=1;s_semi=7;s_fine=0;s_fm=0.5;s_mix=0;s_uni=1;s_cut=8000;s_res=0.05;s_drive=0;s_fenv=0;"
          "s_aa=0.001;s_ad=1.4;s_as=0;s_ar=0.8;s_level=2;dly_mix=0.3;dly_time=2;dly_fb=0.45" },
        { "LEADS \xc2\xb7 UTOPIA", "Dark Siren", 10, 0.50f, 0.f, 0.50f, 0.35f, 0.60f, -1, 0, 0, 0.4f, 3, 0, 0, 1, 0.6f, 0,
          "s_w1=0;s_w2=0;s_o1=-1;s_o2=-1;s_fine=6;s_mix=0.5;s_uni=5;s_det=0.3;s_cut=1200;s_res=0.4;s_drive=0.25;s_fenv=0.1;"
          "s_aa=0.05;s_ad=1;s_as=1;s_ar=1;s_lrate=0.15;s_ltgt=1;s_ldepth=0.4;s_glide=0.45;s_mono=1;"
          "dly_mix=0.2;dly_time=3;dly_fb=0.4" },
    } };
    return p;
}
} // namespace ohr
