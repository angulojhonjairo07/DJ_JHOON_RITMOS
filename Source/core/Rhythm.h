// Ritmo melódico: el piano o la guitarra llevan el ritmo con notas del acorde.
#pragma once
#include "Drums.h"
namespace ritmos {
// 0 1 2 = nota del acorde, O = fundamental en octavas, C = acorde corto
inline const char* rhythmPatterns[9] {
    "0..1..2...0.1...",                 // Trap: pluck
    "0.2.1..0.2.1..2.",                 // Detroit: piano con rebote
    "0..2..1.0.2..1.2",                 // Afrobeat: guitarra
    "...C..C....C..C.",                 // Reggaetón: golpes de dembow
    "0.C...C.1.C...C.",                 // Dancehall: skank
    "O...1.2...O...1...2...O...1...2.", // Salsa: montuno
    "O.1.2.O...1.2.O...2.1.O...2.1.2.", // Brava: montuno denso
    "0...1...2...1.O...2...1...0...1.", // Romántica: arpegio
    "O..1..2...1.O..." };               // Choke
inline Notes makeRhythm(const GenSet& s, unsigned seed, int track)
{
    std::mt19937 r(seed);
    Notes v;
    const char* p = rhythmPatterns[s.genre];
    const int len = (int) std::strlen(p);
    const bool salsa = s.genre >= 5 && s.genre <= 7;
    const int shift = (int) (r() % 3); // cambia la inversión del motivo
    for (int i = 0; i < 64; ++i)
    {
        char c = p[i % len];
        if (c == '.') continue;
        // en salsa el último golpe del compás anticipa el acorde siguiente
        const auto chord = chordAt(s, salsa && i % 16 >= 14 ? (i + 2) % 64 : i, 4);
        const int vel = i % 8 == 0 ? 110 : 88 + (int) (r() % 14);
        if (c == 'C') { for (int n : chord) put(v, s, i, 1.5, n, vel, track); continue; }
        int k = c == 'O' ? 0 : (c - '0' + shift) % 3;
        if (i >= 48 && (int) (r() % 6) < s.variation) k = (k + 1) % 3;
        put(v, s, i, 2, chord[(std::size_t) k], vel, track);
        if (c == 'O' || salsa) put(v, s, i, 2, chord[(std::size_t) k] + 12, vel - 8, track);
    }
    return v;
}
}
