#include "../Source/core/Music.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(c) if(!(c)){std::printf("FALLO: %s\n",#c);return EXIT_FAILURE;}
int main()
{
    using namespace ritmos;
    CHECK(noteInScale(0, scales[0], 0, 4) == 60);
    CHECK(noteInScale(0, scales[1], 2, 4) == 63);
    CHECK(noteInScale(0, scales[0], 7, 4) == 72);
    CHECK(noteInScale(0, scales[0], -1, 4) == 59);
    CHECK(noteInScale(9, scales[4], 5, 3) == 69);
    CHECK(genres.size() == 9);
    std::puts("OK: motor musical");
}

#include "../Source/core/Notes.h"
#include <cassert>
static const bool notesTested = [] {
    using namespace ritmos;
    Note n {17.0, 1.0, 200, 0, 0};
    clampNote(n, 16.0);
    if (n.start != 15.0 || n.pitch != 127 || n.vel != 1) std::abort();
    if (snap(1.13, 0.25) != 1.25) std::abort();
    History h; Notes v; h.push(v); v.push_back(n);
    History::step(h.undo, h.redo, v); if (!v.empty()) std::abort();
    History::step(h.redo, h.undo, v); if (v.size() != 1) std::abort();
    return true;
}();

#include "../Source/core/Generators.h"
static const bool generatorsTested = [] {
    using namespace ritmos;
    for (int g = 0; g < 9; ++g)
        for (int sc = 0; sc < 7; ++sc)
            for (unsigned seed = 1; seed < 20; ++seed)
            {
                GenSet s; s.genre = g; s.scale = sc; s.root = (int) seed % 12; s.arpRate = (int) seed % 4;
                s.complexity = (int) seed % 4; s.role = (int) seed % 9; s.arpMode = (int) seed % 4;
                for (auto f : { makeChords, makeBass, makeMelody, makeArp })
                {
                    const auto v = f(s, seed, 0);
                    if (v.empty()) { std::printf("vacio %d %d\n", g, sc); std::abort(); }
                    for (auto& n : v)
                    {
                        if (n.start < 0 || n.start + n.len > 16.001) std::abort();
                        const auto& h = harmony(s);
                        bool in = false;
                        for (int i = 0; i < h.size; ++i) in = in || (s.root + h.steps[(std::size_t) i]) % 12 == n.pitch % 12;
                        if (! in) { std::printf("fuera de escala g=%d s=%d\n", g, sc); std::abort(); }
                    }
                }
            }
    std::puts("OK: generadores");
    return true;
}();

#include "../Source/core/Drums.h"
static const bool drumsTested = [] {
    using namespace ritmos;
    for (int g = 0; g < 9; ++g)
    {
        GenSet s; s.genre = g;
        if (makeDrums(s, 1).empty()) std::abort();
        for (int d = 0; d < drumCount; ++d)
        {
            const auto n = std::strlen(drumPatterns[g][d]);
            if (n != 0 && n != 16 && n != 32) { std::printf("patron %d %d\n", g, d); std::abort(); }
            if (makeDrums(s, 2, d).empty()) std::abort();
        }
    }
    std::puts("OK: percusion");
    return true;
}();

#include "../Source/core/Rhythm.h"
static const bool rhythmTested = [] {
    using namespace ritmos;
    for (int g = 0; g < 9; ++g)
    {
        GenSet s; s.genre = g;
        for (std::size_t i = 0; i < rhythmPatterns[g].size(); ++i)
        {
            const auto n = std::strlen(rhythmPatterns[g][i]);
            s.variant = (int) i;
            if ((n != 16 && n != 32) || makeRhythm(s, 3, 1).empty()) { std::printf("ritmo %d %d: %d\n", g, (int) i, (int) n); std::abort(); }
        }
    }
    std::puts("OK: ritmo melodico");
    return true;
}();

// Prueba de estrés: combinaciones extremas de todos los ajustes.
static const bool stressTested = [] {
    using namespace ritmos;
    std::mt19937 r(7);
    for (int i = 0; i < 20000; ++i)
    {
        GenSet s;
        s.genre = (int) (r() % 9); s.scale = (int) (r() % 7); s.root = (int) (r() % 12);
        s.octave = (int) (r() % 5) - 2; s.role = (int) (r() % 9); s.complexity = (int) (r() % 4);
        s.variation = (int) (r() % 3); s.inversion = (int) (r() % 3); s.chords = 1 + (int) (r() % 4);
        s.restrictScale = r() % 2; s.arpMode = (int) (r() % 4); s.arpRate = (int) (r() % 4);
        s.arpOct = 1 + (int) (r() % 3); s.swing = (int) (r() % 4); s.gate = (int) (r() % 4);
        s.prob = (int) (r() % 4); s.steps = 4 * (1 + (int) (r() % 4)); s.variant = (int) (r() % 100); s.mood = (int) (r() % 4); s.prog = (int) (r() % 8);
        if (r() % 3 == 0) for (unsigned k = 0; k <= r() % 16; ++k) s.progression.push_back((int) (r() % 7));
        for (auto f : { makeChords, makeBass, makeMelody, makeArp, makeRhythm, makePad })
            for (auto& n : f(s, (unsigned) r(), 0))
                if (n.start < 0 || n.len <= 0 || n.start + n.len > 16.001 || n.pitch < 0 || n.pitch > 127
                    || n.vel < 1 || n.vel > 127) std::abort();
        makeDrums(s, (unsigned) r());
    }
    std::puts("OK: estres (20000 combinaciones)");
    return true;
}();

#include "../Source/core/Arrange.h"
static const bool arrangeTested = [] {
    using namespace ritmos;
    for (int g = 0; g < 9; ++g)
        for (int idea = 0; idea < 3; ++idea)
        {
            GenSet s; s.genre = g;
            auto mel = makeMelody(s, 5, 0), chords = makeChords(s, 1, 7);
            const auto before = mel.size();
            arrange(mel, g, idea, 0);
            if (mel.empty() || mel.size() >= before || chords.empty()) { std::printf("dialogo %d %d\n", g, idea); std::abort(); }
        }
    std::puts("OK: dialogo");
    return true;
}();
