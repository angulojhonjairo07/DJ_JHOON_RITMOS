// Motor musical puro (sin JUCE ni interfaz).
#pragma once
#include <array>
#include <cstddef>

namespace ritmos {

struct Genre { const char* name; int bpm; double swing; int scale; }; // scale: la que se elige al pulsar el género

inline constexpr std::array<Genre, 14> genres {{
    {"TRAP",140,0.00,6}, {"DETROIT",100,0.12,2}, {"AFROBEAT",105,0.10,1},
    {"REGGAETÓN",94,0.00,1}, {"DANCEHALL",100,0.05,1}, {"SALSA",180,0.00,2},
    {"SALSA BRAVA",195,0.00,2}, {"SALSA ROMÁNTICA",170,0.00,1}, {"BOOM BAP",92,0.25,1},
    {"POP",110,0.00,0}, {"R&B",80,0.15,5}, {"EDM",128,0.00,1}, {"HOUSE",124,0.10,5}, {"TECHNO",132,0.00,6} }};

struct Scale { const char* name; std::array<int,7> steps; int size; };

inline constexpr std::array<Scale, 7> scales {{
    {"Mayor",{0,2,4,5,7,9,11},7}, {"Menor natural",{0,2,3,5,7,8,10},7},
    {"Menor armónica",{0,2,3,5,7,8,11},7}, {"Menor melódica",{0,2,3,5,7,9,11},7},
    {"Pentatónica menor",{0,3,5,7,10},5}, {"Dórico",{0,2,3,5,7,9,10},7},
    {"Frigio",{0,1,3,5,7,8,10},7} }};

// root: 0 = C ... 11 = B. degree puede ser negativo.
inline int noteInScale(int root, const Scale& s, int degree, int octave)
{
    int oct = degree / s.size, i = degree % s.size;
    if (i < 0) { i += s.size; --oct; }
    return 12 * (octave + 1 + oct) + root + s.steps[static_cast<std::size_t>(i)];
}
}
