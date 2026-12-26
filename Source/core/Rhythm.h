// Ritmo melódico: el piano o la guitarra llevan el ritmo con notas del acorde.
#pragma once
#include "Drums.h"
namespace ritmos {
// 0 1 2 = nota del acorde, O = fundamental en octavas, C = acorde corto
inline const std::vector<const char*> rhythmPatterns[9] {
    { "0...1...2...1...", "0.....0.1...2...", "0.0...1...2.....", "0...1...2.1.0..." },
    { "0.2.1..0.2.1..2.", "0..0.2..1..0.2..", "0.1.0..2.0.1..0.", "C..0..C...0.C..." },
    { "0..2..1.0.2..1.2", "0.1..2.0..1.2...", "..0.1.2...0.2.1.", "0..0.1..2..1.0.." },
    { "...C..C....C..C.", "C..C..C.C..C..C.", "0..1..2.0..1..2.", "..C...C.0.1...C." },
    { "0.C...C.1.C...C.", "..C...C...C...C.", "O..C..C.O..C..C.", "..CC..C...CC..C.",
      "0..1..C.0..2..C.", "C..C..0.1.C..C.2", "0.1.2.C...C.2.1." },
    { "O...1.2...O...1...2...O...1...2.", "O.2.1...2.O...1.2...O.1...2.O...",
      "1...O.2...1...O.2.1...O...2.1...", "O...C...2.1...O...C.....1.2.O...",
      "C.....O.2...1...C...2...O.1...2.", "O.1.2.1.O...2...O.2.1.2.O...1..." },
    { "O.1.2.O...1.2.O...2.1.O...2.1.2.", "O...2.1.O.2...1.2.O.1...O.2.1.2.",
      "C...O.1.2...C...O.2.1...C.O.1.2.", "O.2.1.2.O.2.1.2.1.O.2.O.1.O.2.1.",
      "1.2.O...C...1.2.O...C...1.O.2.1." },
    { "0...1...2...1.O...2...1...0...1.", "O.......1...2...O.......2...1...",
      "C.....0.1...2...C.....2.1...0...", "0.1.2...1...0...0.2.1...2...1..." },
    { "C.....C...C.....", "0...1.0...2.1...", "C..C......C.0.1.", "0.2...1...0.2..." } };
inline Notes makeRhythm(const GenSet& s, unsigned seed, int track)
{
    std::mt19937 r(seed);
    Notes v;
    const auto& set = rhythmPatterns[s.genre];
    const std::size_t count = set.size(), main = (std::size_t) s.variant % count;
    // La tercera frase responde con un segundo patrón para que no sea un solo ritmo.
    const char* second = set[(main + 1 + r() % (count - 1)) % count];
    const bool salsa = s.genre >= 5 && s.genre <= 7;
    const int shift = (int) (r() % 3); // cambia la inversión del motivo
    for (int i = 0; i < 64; ++i)
    {
        const char* p = (i >= 32 && i < 48) ? second : set[main];
        char c = p[i % (int) std::strlen(p)];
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
