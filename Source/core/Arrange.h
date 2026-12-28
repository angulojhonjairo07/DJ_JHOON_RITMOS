// Pregunta y respuesta dentro de la melodía; las demás pistas no se tocan.
#pragma once
#include "Rhythm.h"
namespace ritmos {
inline void arrange(Notes& v, const GenSet& s, int track)
{
    const bool salsa = s.genre >= 5 && s.genre <= 7; // la salsa conserva su patrón original
    if (track != 0 || salsa || s.role == Pad || s.role == Strings) return;
    Notes out;
    for (int bar = 0; bar < 4; ++bar)
    {
        const bool answer = bar % 2 == 1;
        int last = 0;
        for (auto n : v)
        {
            const double at = n.start - bar * 4.0;
            if (at < 0 || at >= (answer ? 2.0 : 3.0)) continue;
            n.len = std::min(n.len, (answer ? 2.0 : 3.5) - at);
            last = n.pitch;
            out.push_back(n);
        }
        if (! answer) continue; // la pregunta deja aire; la respuesta cierra en la fundamental
        int close = noteInScale(s.root, harmony(s), degreeAt(s, bar * 16) % 7, 4 + s.octave);
        while (last > 0 && close < last - 6) close += 12;
        while (last > 0 && close > last + 6) close -= 12;
        Note end { bar * 4.0 + 2.0, 1.5, close, 100, track };
        clampNote(end, 16.0);
        out.push_back(end);
    }
    v = out;
}
}
