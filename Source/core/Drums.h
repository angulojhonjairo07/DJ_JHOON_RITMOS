// Percusión: patrones de 16 (1 compás) o 32 pasos (2 compases, p. ej. clave).
#pragma once
#include "Generators.h"
#include <cstring>
namespace ritmos {
inline constexpr int drumCount = 11, drumTrack = 8;
inline constexpr int drumNotes[drumCount] {36,38,39,42,46,37,63,60,56,65,75};
inline const char* drumNames[drumCount] {"Kick","Snare","Clap","Hi-hat","Open hat","Percusión",
                                         "Conga","Bongó","Campana","Timbal","Clave"};
#define CLAVE23 "....x...x.......x.....x.....x..."
#define CLAVE32 "x.....x.....x.......x...x......."
// orden: kick, snare, clap, hat, open, perc, conga, bongó, campana, timbal, clave
inline const char* drumPatterns[14][drumCount] {
 {"x......x..x.....","","........x.......","x.x.x.x.x.x.x.x.","..............x.","","","","","",""},
 {"x..x......x..x..","","....x.......x...","x.xxx.x.x.xxx.x.","..x.......x.....",".......x.......x","","","","",""},
 {"x..x..x...x.x...","","............x...","x.xxx.xxx.xxx.xx","......x.......x.","..x..x....x..x..","....x..x....x.xx","","x..x..x...x.x...","",""},
 {"x...x...x...x...","...x..x....x..x.","","x.x.x.x.x.x.x.x.","..............x.","","","","","",""},
 {"x.....x.x.....x.","...x..x....x..x.","............x...","..x...x...x...x.","","x..x..x.x..x..x.","","","","",""},
 {"","","","","","","....x.......x.x.","x.x.x.x.x.x.x.x.","x...x...x...x...","x...x.x...x.x.x.",CLAVE23},
 {"x.......x.......","","","","","","..x.x..x..x.x.xx","x.x.x.xxx.x.x.x.","x...x.x.x...x.x.","x.x.xx.x.xx.x.xx",CLAVE32},
 {"","","","","","","....x.......x.x.","x...x...x...x...","x.......x.......","",CLAVE23},
 {"x......x.xx.....","....x.......x...","","x.x.x.x.x.x.x.x.","..............x.","","","","","",""},
 {"x.......x.x.....","","....x.......x...","x.x.x.x.x.x.x.x.","..............x.","","","","","",""},
 {"x......x..x.....","....x.......x...","","x.x.x.xxx.x.x.x.","......x.........","","","","","",""},
 {"x...x...x...x...","","....x.......x...","x.x.x.x.x.x.x.x.","..x...x...x...x.","","","","","",""},
 {"x...x...x...x...","","....x.......x...","x.x.x.x.x.x.x.x.","..x...x...x...x.",".......x.......x","","","","",""},
 {"x...x...x...x...","","....x.......x...","xx.xxx.xxx.xxx.x","..x...x...x...x.","...x......x..x..","","","","",""}};

// only < 0: todos los instrumentos; si no, solo ese.
inline Notes makeDrums(const GenSet& s, unsigned seed, int only = -1)
{
    std::mt19937 r(seed);
    Notes v;
    for (int d = 0; d < drumCount; ++d)
    {
        if (only >= 0 && d != only) continue;
        const char* p = drumPatterns[s.genre][d];
        int len = (int) std::strlen(p);
        const bool empty = len == 0;
        if (empty && only < 0) continue;
        if (empty) { p = "..x...x...x...x."; len = 16; }
        for (int i = 0; i < 64; ++i)
        {
            bool hit = p[i % len] == 'x';
            const bool fixed = d == 10 || d == 0; // clave y kick no se alteran
            const bool ghost = ! fixed && ! hit && (d == 3 || i >= 56) && (int) (r() % 100) < s.variation * 7;
            if (! hit && ! ghost) continue;
            const int vel = ghost ? 55 : (i % 8 == 0 ? 115 : 85 + (int) (r() % 16));
            put(v, s, i, 1, drumNotes[d], vel, drumTrack);
        }
    }
    return v;
}
}
