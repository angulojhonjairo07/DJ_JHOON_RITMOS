// Generadores algorítmicos (sin JUCE). 4 compases, 16 pasos por compás.
#pragma once
#include "Music.h"
#include "Notes.h"
#include <random>
#include <string>
namespace ritmos {
// roles de melodía
enum Role { Lead, Pad, Bell, Pluck, Piano, Guitar, Marimba, Strings, Brass };
struct GenSet {
    int genre = 0, root = 0, scale = 1, octave = 0, role = Lead;
    int complexity = 0;   // 0 tríada, 1 sus4, 2 séptima, 3 novena
    int variation = 1;    // 0 baja, 1 media, 2 alta
    int inversion = 0, chords = 4;
    bool restrictScale = true;
    int mood = 0, prog = 0; // ánimo: 0 género, 1 alegre, 2 triste, 3 oscuro
    int variant = 0;     // qué ritmo melódico usar
    int arpMode = 0, arpRate = 2, arpOct = 1, swing = 0, gate = 2, prob = 3, steps = 16;
    std::vector<int> progression; // grados 0..6; vacío = la del género
};
inline constexpr int progressions[14][4] {{0,5,1,6},{0,1,0,4},{0,3,5,4},{0,5,2,6},{0,6,0,4},
                                         {0,3,4,0},{0,3,4,3},{0,5,1,4},{0,3,5,4},{0,4,5,3},{0,3,6,2},{5,3,0,4},{0,6,3,4},{0,0,5,6}};
// 8 progresiones por ánimo (grados de la escala)
inline constexpr int moodProgressions[3][16][4] {
 {{0,4,5,3},{0,3,4,3},{0,5,3,4},{3,4,0,5},{0,2,3,4},{1,4,0,3},{0,3,0,4},{5,3,0,4},
  {0,5,1,4},{0,2,5,4},{3,0,4,5},{0,4,3,4},{1,4,2,5},{0,3,1,4},{5,4,3,4},{0,1,3,4}},
 {{0,5,2,6},{0,3,5,4},{0,6,5,6},{5,6,0,4},{0,2,6,3},{0,3,0,4},{0,5,3,4},{3,4,0,6},
  {0,2,3,4},{0,5,6,4},{3,6,2,5},{0,4,5,3},{5,4,0,2},{0,6,3,4},{2,6,0,3},{0,3,4,5}},
 {{0,1,0,6},{0,5,1,6},{0,1,2,1},{0,6,1,2},{0,3,1,6},{0,5,6,1},{0,1,6,5},{0,3,5,1},
  {0,1,3,1},{0,6,5,1},{0,5,3,1},{0,2,1,6},{0,3,6,1},{0,1,5,3},{0,6,2,1},{0,5,0,1}} };
inline const char* melodyRhythm[14] {
    "x.....x...x.x...", "x..x..x...x..x..", "x..x..x.x.x..x..", "x..x..x.x..x..x.",
    "x.x...x..x..x...", "x.x..x.x.x.x.x.x", "xx.x.x.xx.x.x.x.", "x...x.x.....x...", "x...x.x...x.....",
    "x.x.x..x..x.x...", "x..x..x.....x.x.", "x..x..x..x..x.x.", "..x..x....x..x..", "x.x..x.x.x..x.x." };
inline const char* bassRhythm[14] {
    "x......x..x.....", "x..x....x.x..x..", "x.....x.x..x....", "x..x..x.x..x..x.",
    "x.....x.....x...", "......x.....x...", "...x..x.....x.x.", "......x.....x...", "x......x.x...x..",
    "x...x...x.x.x...", "x.....x...x.....", "..x...x...x...x.", "..x...x...x..x..", "..xx..xx..xx..xx" };

inline const Scale& harmony(const GenSet& s) { return scales[s.scale == 4 ? 1u : (std::size_t) s.scale]; }
inline int degreeAt(const GenSet& s, int step)
{
    const int count = s.progression.empty() ? std::max(1, std::min(4, s.chords)) : (int) s.progression.size();
    const int i = step * count / 64;
    if (! s.progression.empty()) return s.progression[(std::size_t) i];
    if (s.mood == 0 && s.prog == 0) return progressions[s.genre][i];
    const int mood = s.mood > 0 ? s.mood - 1 : s.scale == 0 ? 0 : s.scale == 6 ? 2 : 1;
    return moodProgressions[mood][s.prog % 16][i];
}
inline std::vector<int> chordAt(const GenSet& s, int step, int octave)
{
    const int d = degreeAt(s, step);
    std::vector<int> degrees { d, d + (s.complexity == 1 ? 3 : 2), d + 4 };
    if (s.complexity >= 2) degrees.push_back(d + 6);
    if (s.complexity == 3) degrees.push_back(d + 8);
    std::vector<int> out;
    for (int x : degrees) out.push_back(noteInScale(s.root, harmony(s), x, octave + s.octave));
    for (int i = 0; i < s.inversion && i < (int) out.size(); ++i) out[(std::size_t) i] += 12;
    std::sort(out.begin(), out.end());
    return out;
}
inline void put(Notes& v, const GenSet& s, double step, double len, int pitch, int vel, int track)
{
    const int i = (int) step;
    const double swung = step + (i % 2 ? (s.swing * 0.1 + genres[(std::size_t) s.genre].swing) : 0.0);
    Note n { swung / 4.0, len / 4.0, pitch, vel, track };
    clampNote(n, 16.0);
    v.push_back(n);
}
inline Notes makeChords(const GenSet& s, unsigned, int track)
{
    Notes v;
    std::vector<int> previous;
    // cada acorde se sostiene completo hasta que entra el siguiente
    for (int step = 0, next; step < 64; step = next)
    {
        for (next = step + 1; next < 64 && degreeAt(s, next) == degreeAt(s, step);) ++next;
        // elige la inversión que menos se mueve; el ánimo fija el registro
        const bool bright = s.mood == 1 || (s.mood == 0 && s.scale == 0);
        const double centre = (bright ? 62.0 : s.mood == 3 || s.scale == 6 ? 53.0 : 57.0) + 12 * s.octave;
        GenSet colour = s;
        if (s.variant % 4 == 1) colour.complexity = std::max(2, s.complexity); // séptimas
        if (s.variant % 4 == 2) colour.complexity = 3;                         // novenas
        auto c = chordAt(colour, step, 3), best = c;
        double cost = 1e9;
        for (int inv = -4; inv <= 4; ++inv)
        {
            auto t = c;
            for (int i = 0; i < inv; ++i) { t.front() += 12; std::sort(t.begin(), t.end()); }
            for (int i = 0; i > inv; --i) { t.back() -= 12; std::sort(t.begin(), t.end()); }
            double mean = 0;
            for (int p : t) mean += p;
            mean /= (double) t.size();
            double now = std::abs(mean - centre) * 0.6;
            for (std::size_t i = 0; i < t.size() && i < previous.size(); ++i) now += std::abs(t[i] - previous[i]);
            if (now < cost) { cost = now; best = t; }
        }
        if (s.genre >= 5 && s.genre <= 7) best = c; // salsa: posición original
        previous = best;
        if (s.variant % 4 == 3 && best.size() > 2) best[1] += 12; // abierto
        for (int p : best) put(v, s, step, next - step, p, 85, track);
    }
    return v;
}
inline Notes makePad(const GenSet& s, unsigned, int track)
{
    Notes v;
    for (int step = 0, next; step < 64; step = next)
    {
        for (next = step + 1; next < 64 && degreeAt(s, next) == degreeAt(s, step);) ++next;
        const auto c = chordAt(s, step, 4);
        const int shape = s.variant % 4;
        std::vector<int> notes { c.front(), c.back() };
        if (shape == 1) notes = { c[1], c.back() };
        if (shape == 2) notes = { c.front(), c[1] + 12 };
        if (shape == 3) notes = c;
        for (int p : notes) put(v, s, step, next - step, p, 66, track);
    }
    return v;
}
inline Notes makeBass(const GenSet& s, unsigned seed, int track)
{
    std::mt19937 r(seed);
    Notes v;
    const bool salsa = s.genre >= 5 && s.genre <= 7;
    for (int i = 0; i < 64; ++i)
    {
        const bool extra = i % 2 == 0 && (int) (r() % 100) < s.variation * 5;
        if (bassRhythm[s.genre][i % 16] != 'x' && ! extra) continue;
        // el tumbao anticipa el acorde siguiente en el cuarto tiempo
        int d = degreeAt(s, salsa && i % 16 >= 12 ? (i + 4) % 64 : i);
        if (r() % 6 < (unsigned) s.variation) d += 4;
        const int p = noteInScale(s.root, harmony(s), d % 7, 2 + s.octave);
        const double len = s.genre == 0 ? 5 : (salsa ? 4 : 2);
        put(v, s, i, std::min<double>(len, 64 - i), p, i % 4 == 0 ? 112 : 96, track);
    }
    return v;
}
inline Notes makeMelody(const GenSet& s, unsigned seed, int track)
{
    std::mt19937 r(seed);
    Notes v;
    const Scale& sc = scales[(std::size_t) s.scale];
    if (s.role == Pad || s.role == Strings)
    {
        GenSet p = s; p.complexity = 0;
        for (int i = 0; i < 64; i += 16)
        {
            const auto c = chordAt(p, i, 4);
            put(v, p, i, 16, c[r() % c.size()], 70, track);
        }
        return v;
    }
    if (s.genre == 0) // Trap: frases pausadas a tiempo, con dos ideas que se alternan
    {
        const char* phrases[] {"x...x...x...x...", "x.......x...x...", "x...x...x.x.x...", "x.x.x...x.......", "x.......x.x.x.x."};
        int degree = 0;
        for (int i = 0; i < 64; ++i)
        {
            const int q = i % 16;
            const char* phrase = phrases[(s.variant + (i / 16 % 2) * 2) % 5];
            if (phrase[q] != 'x') continue;
            int end = q + 1;
            while (end < 16 && end < q + 4 && phrase[end] != 'x') ++end;
            degree = q == 0 ? degreeAt(s, i) % 7 : std::max(-3, std::min(6, degree + (int) (r() % 3) - 1));
            int p = noteInScale(s.root, sc, degree, 4 + s.octave);
            if (q == 0) p = chordAt(s, i, 4)[r() % 3];
            put(v, s, i, end - q, p, q % 8 == 0 ? 105 : 90, track);
        }
        return v;
    }
    // Motivo de un compás: pasos y movimientos se repiten; el 4º compás varía.
    bool hit[16]; int move[16];
    for (int i = 0; i < 16; ++i)
    {
        const bool base = melodyRhythm[s.genre][i] == 'x';
        hit[i] = i == 0 || (base ? r() % 10 < 9 : (int) (r() % 100) < s.variation * 6);
        if (s.role == Brass && i % 16 > 7) hit[i] = false;
        move[i] = (int) (r() % 5) - 2;
    }
    int degree = 0;
    for (int i = 0; i < 64; ++i)
    {
        const int q = i % 16;
        if (q == 0) degree = degreeAt(s, i) % 7;
        const bool vary = i >= 48 && q >= 8;
        if (! hit[q] && ! (vary && r() % 8 == 0)) continue;
        const bool dark = s.genre <= 1;
        degree = std::max(-3, std::min(dark ? 4 : 10, degree + (vary ? (int) (r() % 5) - 2 : move[q])));
        const int oct = (! dark && (s.role == Bell || s.role == Marimba) ? 5 : 4) + s.octave;
        int p = noteInScale(s.root, sc, degree, oct);
        if (q % 8 == 0) // tiempo fuerte: nota del acorde más cercana
        {
            int best = 127;
            for (int c : chordAt(s, i, oct))
                for (int t : { c - 12, c, c + 12 })
                    if (std::abs(t - p) < std::abs(best - p)) best = t;
            p = best;
        }
        else if (! s.restrictScale && r() % 8 == 0) ++p;
        const double len = dark ? 3 : (s.role == Lead) ? 2 : 1;
        put(v, s, i, len, p, q % 4 == 0 ? 108 : 88, track);
        if (s.role == Piano && s.genre >= 5) put(v, s, i, len, p + 12, 90, track); // montuno en octavas
    }
    return v;
}
inline Notes makeArp(const GenSet& s, unsigned seed, int track)
{
    std::mt19937 r(seed);
    Notes v;
    const int every = 16 / (4 << s.arpRate > 16 ? 16 : 4 << s.arpRate);
    const double unit = s.arpRate == 3 ? 0.5 : every;
    int k = 0;
    for (double step = 0; step < 64; step += unit, ++k)
    {
        const int pos = k % std::max(1, s.steps);
        std::vector<int> pool;
        for (int o = 0; o < s.arpOct; ++o)
            for (int p : chordAt(s, (int) step, 4 + o)) pool.push_back(p);
        std::sort(pool.begin(), pool.end());
        const int n = (int) pool.size(), cycle = std::max(1, 2 * n - 2);
        int i = pos % n;
        if (s.arpMode == 1) i = n - 1 - i;
        if (s.arpMode == 2) { i = pos % cycle; if (i >= n) i = cycle - i; }
        if (s.arpMode == 3) i = (int) (r() % (unsigned) n);
        if ((int) (r() % 4) > s.prob) continue;
        put(v, s, step, unit * (s.gate + 1) / 4.0, pool[(std::size_t) i], pos % 4 == 0 ? 105 : 85, track);
    }
    return v;
}
}
